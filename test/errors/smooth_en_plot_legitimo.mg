% EXPECT_NO_WARN: Aviso
% `smooth` dentro de un plot mide en la página. La prueba se mide sola: si algo sale
% mal, usa una variable que no existe y aborta.
display_size 9 7
plot(x=(0,6), y=(0,1000), box=(1.5,1, 7,5.5)) {
    path c = smooth { 0 0  1 800  2 850  3 880  4 900  6 910 }
    bezier(&c)
    % Medida en datos, la curva salía del origen hacia la izquierda.
    for i = 1 to 20 {
        p = point_at(&c, i/100, curve=true)
        if p[0] < 0 { x = la_curva_se_sale_del_eje }
    }
}
% Con el eje en logaritmo, un control calculado en datos caía bajo cero y abortaba.
plot(x=(0,60), y=(0.1,100), yscale="log", box=(1.5,1, 7,5.5)) {
    smooth { 0 100  1 1.2  50 1  60 0.5 }
}
% El cuerpo de una struct va en sus coordenadas, no en las del plot que la llama.
path fuera = smooth { 0 0  1 5  3 6 }
struct Arco() {
    path a = smooth { 0 0  1 5  3 6 }
    p = point_at(&a, 0.2, curve=true)
    q = point_at(&fuera, 0.2, curve=true)
    if abs(p[0]-q[0]) > 0.000001 { x = la_struct_midio_en_datos }
    bezier(&a)
}
plot(x=(0,6), y=(0,1000), box=(1.5,1, 7,5.5)) { Arco() }
