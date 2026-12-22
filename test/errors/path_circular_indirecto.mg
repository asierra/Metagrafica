% EXPECT: el path 'n' está definido en términos de sí mismo
% El mismo círculo, pasando por otro path.
path n = { 0 0  1 2  3 1 }
path m = reverse(&n)
path n = flip_x(&m)
polyline(&n)
