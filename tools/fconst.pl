#!/usr/bin/perl -p
# fconst.pl: filter over preprocessed C: round floating constants to their own type.  With -fexcess-precision=standard on the
# x87 gcc keeps "0.9f" at 80 bits; the original compiler stored a 32-bit constant.  Strings, characters and line markers stay.
next if /^\s*#/;
s{("(?:\\.|[^"\\])*"|'(?:\\.|[^'\\])*')|(?<![\w.])((?:\d+\.\d*|\.\d+)(?:[eE][+-]?\d+)?|\d+[eE][+-]?\d+)([fF]?)(?![\w.])}{defined $1 ? $1 : $3 ? "((float)$2f)" : "((double)$2)"}ge;
