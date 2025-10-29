#!/bin/bash
(yes "" | head -1 | ./memoria_logica) &
PID=$!
sleep 1
cat /proc/$PID/maps > maps_proceso.txt 2>&1 || echo "No se pudo capturar maps"
kill -9 $PID 2>/dev/null
wait $PID 2>/dev/null
