% En un include nombra el incluido: la posición se guarda en el AST y se lee
% cuando el archivo ya se cerró.
% EXPECT: Error de evaluación en inc/eval2.mg:2:1: variable no definida: hueco
polyline { 0 0  1 1 }
include "inc/eval2.mg"
