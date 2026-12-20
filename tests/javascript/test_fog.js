// Exercise the original short range with the current adaptive RGB565/RGBA fog
// reference. test_adaptive_fog.js also runs separately at the default 255.
process.argv[2] = '80';
require('./test_adaptive_fog.js');
