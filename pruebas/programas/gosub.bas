main:
    gosub dos
    gosub tres
    goto main
dos:
    toggle B.2
    wait 1
    return
tres:
    toggle B.3
    pause 500
    return
