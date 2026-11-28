% Escribir a un directorio que no existe es error antes de compilar, con el mismo
% mensaje en los tres formatos. Va a .pdf a propósito: libharu no abre su archivo
% hasta el final, así que antes el error llegaba tras dibujar la figura entera y
% decía «Error de libharu 0x1017 (detalle 0x0002)».
% OUTPUT: no_existe/x.pdf
% EXPECT: no existe el directorio
polyline { 0 0  1 1 }
