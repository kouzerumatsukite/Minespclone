class PX1DecodeError(Exception):
    pass


class BitReader:
    def __init__(self, data: bytes | bytearray):
        self.data = data
        self.bit_pos = 0
        self.total_bits = len(data) * 8

    def bits_remaining(self) -> int:
        return self.total_bits - self.bit_pos

    def read_bit(self) -> int:
        if self.bit_pos >= self.total_bits:
            raise PX1DecodeError("Unexpected end of bitstream")
        byte_idx = self.bit_pos >> 3
        bit_offset = 7 - (self.bit_pos & 7)  # MSB-first
        self.bit_pos += 1
        return (self.data[byte_idx] >> bit_offset) & 1

    def read_bits(self, n: int) -> int:
        val = 0
        for _ in range(n):
            val = (val << 1) | self.read_bit()
        return val

    def read_stream_count(self) -> int:
        """4-bit first group + 6-bit continuation groups, returns stored + 1."""
        q = self.read_bit()
        val = self.read_bits(4)
        while q == 1:
            q = self.read_bit()
            val = (val << 6) | self.read_bits(6)
        return val + 1

    def read_lz_vlq(self) -> int:
        """7-bit continuation groups, returns stored + 1."""
        val = 0
        while True:
            p = self.read_bit()
            val = (val << 7) | self.read_bits(7)
            if p == 0:
                return val + 1


class PX1Decoder:
    def __init__(self, delta_initial: int = 0, prefill: bool = False, symbol_bits: int = 8,
                 rep: int = 0, rep_shared: bool = False, short_len: bool = False):
        self.short_len = short_len
        # rep > 0: experimental repeat-distance cache (see px_codec_enc.encode)
        self.rep = rep
        self.rep_bits = (rep - 1).bit_length() if rep else 0
        self.reps = {False: [], True: []}
        if rep_shared:
            self.reps[True] = self.reps[False]
        self.sb = symbol_bits                 # 8 = PX1, 16 = PX2
        self.mask = (1 << symbol_bits) - 1
        self.out: list[int] = []   # symbols: bytes (PX1) or 16-bit words (PX2)
        self._initial_byte = delta_initial & self.mask
        self.prev_byte = self._initial_byte
        # prefill=True: both caches start full as [0, 1, ..., 15] (index i holds value i) instead of empty.
        self.abs_lru: list[int] = list(range(16)) if prefill else []
        self.del_lru: list[int] = list(range(16)) if prefill else []

    def _emit_byte(self, val: int) -> None:
        val &= self.mask
        delta = (val - self.prev_byte) & self.mask

        if val in self.abs_lru:
            self.abs_lru.remove(val)
        self.abs_lru.insert(0, val)
        if len(self.abs_lru) > 16:
            self.abs_lru.pop()

        if delta in self.del_lru:
            self.del_lru.remove(delta)
        self.del_lru.insert(0, delta)
        if len(self.del_lru) > 16:
            self.del_lru.pop()

        self.out.append(val)
        self.prev_byte = val

    def _emit_delta(self, delta: int) -> None:
        val = (self.prev_byte + delta) & self.mask
        self._emit_byte(val)

    def _get_abs_lru(self, idx: int) -> int:
        if idx >= len(self.abs_lru):
            raise PX1DecodeError(f"Absolute LRU index {idx} out of bounds (len={len(self.abs_lru)})")
        return self.abs_lru[idx]

    def _get_del_lru(self, idx: int) -> int:
        if idx >= len(self.del_lru):
            raise PX1DecodeError(f"Delta LRU index {idx} out of bounds (len={len(self.del_lru)})")
        return self.del_lru[idx]

    def _decode_adaptive_group(self, br: BitReader, is_delta: bool) -> None:
        b0 = br.read_bit()
        b1 = br.read_bit()
        if b0 == 0 and b1 == 0:      # 00: 2 values x 3 bits
            count, width = 2, 3
        elif b0 == 0 and b1 == 1:    # 01: 3 values x 2 bits
            count, width = 3, 2
        elif b0 == 1 and b1 == 0:    # 10: 6 values x 1 bit
            count, width = 6, 1
        else:                        # 11...
            b2 = br.read_bit()
            if b2 == 0:              # 110: 5 values x 1 bit
                count, width = 5, 1
            else:                    # 111...
                b3 = br.read_bit()
                if b3 == 0:          # 1110: 4 values x 1 bit
                    count, width = 4, 1
                else:                # 1111: 1 value x 4 bits
                    count, width = 1, 4

        for _ in range(count):
            idx = br.read_bits(width)
            if is_delta:
                self._emit_delta(self._get_del_lru(idx))
            else:
                self._emit_byte(self._get_abs_lru(idx))

    def decode(self, payload: bytes | bytearray, expected_size: int | None = None) -> bytes:
        """expected_size is in bytes. PX2 output is little-endian 16-bit words."""
        if expected_size is not None and self.sb == 16:
            if expected_size % 2:
                raise PX1DecodeError("PX2 size must be even")
            expected_size //= 2
        br = BitReader(payload)

        while True:
            if expected_size is not None and len(self.out) >= expected_size:
                if len(self.out) > expected_size:
                    raise PX1DecodeError(f"Decoded {len(self.out)} bytes, expected {expected_size}")
                break

            # Stop cleanly on trailing byte-alignment zero padding when expected_size is omitted
            if expected_size is None and br.bits_remaining() < 8:
                if br.bits_remaining() == 0 or br.read_bits(br.bits_remaining()) == 0:
                    break
                raise PX1DecodeError("Non-zero trailing bits at end of stream")

            op3 = br.read_bits(3)

            if op3 == 0b000:  # Single LRU
                is_delta = br.read_bit() == 1
                idx = br.read_bits(4)
                if is_delta:
                    self._emit_delta(self._get_del_lru(idx))
                else:
                    self._emit_byte(self._get_abs_lru(idx))

            elif op3 == 0b001:  # RAW stream
                count = br.read_stream_count()
                for _ in range(count):
                    self._emit_byte(br.read_bits(self.sb))

            elif op3 in (0b010, 0b011):  # Fixed 4-bit LRU stream
                is_delta = op3 == 0b011
                count = br.read_stream_count()
                for _ in range(count):
                    idx = br.read_bits(4)
                    if is_delta:
                        self._emit_delta(self._get_del_lru(idx))
                    else:
                        self._emit_byte(self._get_abs_lru(idx))

            elif op3 in (0b100, 0b101):  # Adaptive LRU stream
                is_delta = op3 == 0b101
                groups = br.read_stream_count()
                for _ in range(groups):
                    self._decode_adaptive_group(br, is_delta)

            elif op3 in (0b110, 0b111):  # RLE or LZ
                is_delta = op3 == 0b111
                count = br.read_stream_count()
                if count == 1:  # 110_00000 or 111_00000 -> LZ
                    if self.rep:
                        L = self.reps[is_delta]
                        if br.read_bits(1):
                            k = br.read_bits(self.rep_bits)
                            if k >= len(L):
                                raise PX1DecodeError(f"repeat-distance index {k} out of range ({len(L)})")
                            distance = L.pop(k)
                        else:
                            distance = br.read_lz_vlq()
                            if distance in L:
                                L.remove(distance)
                        L.insert(0, distance)
                        del L[self.rep:]
                    else:
                        distance = br.read_lz_vlq()
                    length = br.read_stream_count() if self.short_len else br.read_lz_vlq()
                    if distance > len(self.out):
                        raise PX1DecodeError(f"LZ distance {distance} exceeds history {len(self.out)}")
                    for _ in range(length):
                        src_idx = len(self.out) - distance
                        if is_delta:
                            ref_prev = self._initial_byte if src_idx == 0 else self.out[src_idx - 1]
                            delta = (self.out[src_idx] - ref_prev) & self.mask
                            self._emit_delta(delta)
                        else:
                            self._emit_byte(self.out[src_idx])
                else:  # RLE (count >= 2)
                    if is_delta:
                        delta = br.read_bits(self.sb)
                        for _ in range(count):
                            self._emit_delta(delta)
                    else:
                        val = br.read_bits(self.sb)
                        for _ in range(count):
                            self._emit_byte(val)

        if self.sb == 8:
            return bytes(self.out)
        return b"".join(v.to_bytes(2, "little") for v in self.out)