% Un semáforo
display_size 4 8
world_window 0 4 0 8
struct Semaforo() {
    polygon(fill="black") { 1 1  3 1  3 7  1 7 }
    circle(0.7, fill="red")    { 2 6 }
    circle(0.7, fill="yellow") { 2 4 }
    circle(0.7, fill="green")  { 2 2 }
}
Semaforo()
