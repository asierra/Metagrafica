% El fallo está en el cuerpo de una struct incluida y la causa en la llamada:
% se dan las dos posiciones.
% EXPECT: Error de evaluación en inc/eval_struct.mg:3:3: variable no definida: noexiste
include "inc/eval_struct.mg"
Marca(1)
