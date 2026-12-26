' suspend, resume, restart, task, end en una tarea y gosub desde dos tareas.
start0:
    pause 2000
    sertxd("[",#task,"]")
cuenta:
    inc b0
    sertxd("a",#b0," ")
    pause 400
    goto cuenta

start1:
    pause 3000
    suspend 0
    sertxd("S ")
    pause 1000
    resume 0
    sertxd("R ")
    pause 1000
    restart 0
    sertxd("X ")
    pause 1000
    sertxd("[",#task,"]",13,10)
    pause 3000
    end

start2:
    pause 2000
    gosub hola
    pause 8000
    gosub hola
    goto start2
hola:
    sertxd("h ")
    return
