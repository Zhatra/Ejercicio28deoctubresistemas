# Ejercicio de Laboratorio: Memoria Lógica de un Proceso

**Universidad Nacional Autónoma de México**
**Facultad de Ciencias**
**Ciencias de la Computación**
**Sistemas Operativos | Semestre 2026-1**
**Christian Eulogio Sanchez | 320196872**


---

## 1. Ejecución del Programa memoria_logica.c

### Compilación
```bash
gcc -o memoria_logica memoria_logica.c
```

### Salida del Programa
```
PID: 22124

Segmento .text  (código):        0x5847567e7209
Segmento .data  (global_init):   0x5847567e a058
Segmento .bss   (global_uninit): 0x5847567ea064
Segmento .data  (estático):      0x5847567ea05c
Heap (malloc):                   0x584758531010
Stack (local_main):              0x7ffc65b837a4
Mmap (memoria anónima):          0x7db30da36000

Llamando a funcion_local()...
  [funcion_local] variable local: 0x7ffc65b83784
```

### Inspección de /proc/PID/maps

Las regiones más relevantes del proceso fueron:

```
5847567e6000-5847567e7000 r--p ... memoria_logica_sleep  (.text - solo lectura)
5847567e7000-5847567e8000 r-xp ... memoria_logica_sleep  (.text - ejecutable)
5847567e8000-5847567e9000 r--p ... memoria_logica_sleep  (.rodata)
5847567ea000-5847567eb000 rw-p ... memoria_logica_sleep  (.data/.bss)
584758531000-584758554000 rw-p ... [heap]
7db30d600000-7db30d80b000 r-xp ... /usr/lib/libc.so.6
7db30da36000-7db30da37000 rw-p ... (mmap anónimo)
7ffc65b65000-7ffc65b87000 rw-p ... [stack]
```

### Análisis de coincidencias

**¿Coinciden las regiones?**

Sí, las direcciones impresas por el programa coinciden con las regiones mostradas en `/proc/PID/maps`:

- **Segmento .text** (0x5847567e7209): Está dentro de `5847567e7000-5847567e8000 r-xp` (código ejecutable)
- **Segmento .data** (0x5847567ea058, 0x5847567ea05c): Están dentro de `5847567ea000-5847567eb000 rw-p` (datos con lectura/escritura)
- **Segmento .bss** (0x5847567ea064): También en `5847567ea000-5847567eb000 rw-p`
- **Heap** (0x584758531010): Dentro de `584758531000-584758554000 rw-p [heap]`
- **Stack** (0x7ffc65b837a4, 0x7ffc65b83784): Dentro de `7ffc65b65000-7ffc65b87000 rw-p [stack]`
- **Mmap** (0x7db30da36000): Coincide exactamente con `7db30da36000-7db30da37000 rw-p`

**¿Por qué la pila (stack) tiene direcciones mucho más altas que el código o los datos?**

La arquitectura de memoria lógica en sistemas modernos utiliza un diseño donde:
- El código y los datos estáticos se colocan en direcciones bajas (cerca de 0x00000000)
- El heap crece hacia arriba desde las direcciones bajas
- El stack se coloca en direcciones muy altas (cerca de 0x7fffffffffff en x86-64) y crece hacia abajo

Este diseño maximiza el espacio disponible entre heap y stack, permitiendo que ambos crezcan sin colisionar fácilmente. La separación también ayuda a detectar desbordamientos de buffer (buffer overflows) que intentan corromper el stack desde el heap.

---

## 2. Ejecución del Programa seg_fault.c

### Compilación
```bash
gcc -o seg_fault seg_fault.c
```

### Salida del Programa
```
Intentando leer desde 0x1000...
Segmentation fault (core dumped)
Exit code: 139
```

El programa termina abruptamente con un **Segmentation Fault** antes de poder imprimir el valor leído.

---

## 3. Análisis y Respuestas a las Preguntas

### 1. ¿Qué región de memoria contiene las variables locales?

Las variables locales se almacenan en el **stack** (pila). Como se observó en la ejecución:
- `local_main` en la función `main()` está en la dirección `0x7ffc65b837a4`
- `local` en la función `funcion_local()` está en la dirección `0x7ffc65b83784`

Ambas direcciones pertenecen a la región del stack (`7ffc65b65000-7ffc65b87000`). Las variables locales se crean automáticamente cuando se entra a una función y se destruyen al salir de ella.

### 2. ¿Qué diferencia hay entre el heap y el stack en términos de control de vida útil?

**Stack:**
- Gestión **automática** por el compilador
- Las variables se crean al entrar a una función y se destruyen al salir
- Vida útil limitada al scope de la función
- Estructura LIFO (Last In, First Out)
- Tamaño fijo y limitado

**Heap:**
- Gestión **manual** por el programador mediante `malloc()`, `calloc()`, `realloc()` y `free()`
- La memoria persiste hasta que explícitamente se libera con `free()`
- Vida útil controlada por el programador
- Puede crecer dinámicamente (sujeto a límites del sistema)
- Permite compartir datos entre funciones sin pasar punteros

### 3. ¿Por qué un acceso fuera de rango en el stack puede parecer "funcionar" algunas veces?

Un acceso fuera de rango en el stack puede parecer funcionar porque:

1. **Memoria contigua válida**: El stack es una región grande de memoria mapeada. Un acceso ligeramente fuera de rango podría estar accediendo a otra parte válida del stack (variables de otra función, valores antiguos, etc.)

2. **No hay verificación de límites**: C no verifica automáticamente los límites de arrays. Si accedes `array[100]` en un array de 10 elementos, el compilador simplemente calcula la dirección y la accede.

3. **Permisos de la página**: Toda la región del stack tiene permisos de lectura/escritura (`rw-p`). La MMU solo verifica que la dirección esté mapeada y tenga los permisos correctos, no que sea "lógicamente correcta" para tu programa.

4. **Comportamiento indefinido**: Aunque "funcione", esto es comportamiento indefinido (undefined behavior). Puede funcionar hoy, fallar mañana, o corromper silenciosamente datos.

### 4. ¿Qué papel cumple la MMU en la protección del espacio lógico del proceso?

La **Memory Management Unit (MMU)** es un componente de hardware que:

1. **Traduce direcciones virtuales a físicas**: Convierte las direcciones lógicas que usa el programa en direcciones físicas de RAM mediante tablas de páginas

2. **Verifica permisos**: Antes de cada acceso a memoria, verifica que la página tenga los permisos apropiados (lectura, escritura, ejecución)

3. **Aísla procesos**: Cada proceso tiene su propia tabla de páginas, por lo que un proceso no puede acceder a la memoria física de otro proceso

4. **Genera excepciones**: Si se intenta acceder a una dirección no mapeada o con permisos incorrectos, la MMU genera un **page fault** (trampa de hardware) que el kernel maneja

5. **Implementa protección de memoria**: Previene que código acceda a regiones no permitidas (por ejemplo, escribir en segmento `.text` que es solo lectura)

### 5. ¿Por qué la dirección 0x00001000 no está mapeada?

La dirección `0x00001000` (4096 bytes = 4 KB) no está mapeada por diseño de seguridad:

1. **Protección contra NULL pointer dereference**: Las primeras páginas del espacio de direcciones (típicamente los primeros 64 KB) se dejan sin mapear intencionalmente

2. **Detección de errores**: Si un programa accidentalmente desreferencia un puntero NULL (0x0) o cercano a NULL, el sistema lo detecta inmediatamente con un segmentation fault en lugar de permitir acceso a datos arbitrarios

3. **Estándar de seguridad**: Esta es una práctica estándar en sistemas operativos modernos. Como se ve en `/proc/PID/maps`, la primera región mapeada comienza en direcciones mucho más altas (0x5847567e6000 en nuestro caso)

4. **ASLR**: Address Space Layout Randomization asegura que el código comience en direcciones aleatorias, nunca en las direcciones bajas

### 6. ¿Qué ocurre dentro del kernel cuando se produce un page fault?

Cuando la MMU detecta un acceso inválido, se genera un **page fault**. El kernel realiza los siguientes pasos:

1. **Interrupción de hardware**: La MMU genera una excepción (interrupción) que transfiere el control al kernel

2. **Guardar contexto**: El kernel guarda el estado del proceso (registros, PC, etc.)

3. **Analizar el fallo**: El kernel examina:
   - La dirección que causó el fallo (guardada en un registro especial, típicamente CR2 en x86)
   - El tipo de acceso (lectura, escritura, ejecución)
   - Las tablas de páginas del proceso

4. **Decisión**:
   - **Si es válido** (por ejemplo, página válida pero no cargada en RAM): Carga la página desde disco (swapping/paging) y reintenta
   - **Si es inválido** (dirección no mapeada o sin permisos): Envía señal **SIGSEGV** (Segmentation Violation) al proceso

5. **Manejo de señal**:
   - Si el proceso tiene un manejador de señal, se ejecuta
   - Si no, el comportamiento por defecto es terminar el proceso y opcionalmente generar un core dump

### 7. ¿Qué diferencia hay entre "dirección no mapeada" y "violación de permisos"?

Ambos causan page faults pero son conceptualmente diferentes:

**Dirección no mapeada:**
- La dirección no existe en las tablas de páginas del proceso
- No hay ninguna traducción virtual→física para esa dirección
- Ejemplo: Acceder a `0x00001000` en nuestro programa `seg_fault.c`
- En `/proc/PID/maps` no aparece ninguna región que contenga esa dirección

**Violación de permisos:**
- La dirección SÍ está mapeada y existe en la tabla de páginas
- Pero el tipo de acceso no está permitido por los flags de la página
- Ejemplo: Intentar escribir en el segmento `.text` (que es `r-xp`, solo lectura y ejecución)
- La región existe en `/proc/PID/maps` pero con permisos que no permiten la operación solicitada

Ejemplo práctico:
```c
// Violación de permisos (intentar escribir en .text)
int *p = (int*)&main;
*p = 0;  // SEGFAULT: página mapeada pero sin permiso de escritura

// Dirección no mapeada
int *q = (int*)0x1000;
*q = 0;  // SEGFAULT: dirección no existe en tablas de páginas
```

### 8. ¿Cómo asegura este mecanismo que un proceso no puede dañar a otro?

El mecanismo de memoria virtual con MMU proporciona **aislamiento total entre procesos**:

1. **Espacios de direcciones separados**:
   - Cada proceso tiene su propia tabla de páginas
   - Dos procesos pueden usar la misma dirección virtual (ej: `0x7ffc00000000`) pero mapean a páginas físicas completamente diferentes
   - Un proceso no puede construir una dirección virtual que apunte a la memoria física de otro proceso

2. **Protección por hardware**:
   - La MMU verifica cada acceso a memoria
   - Si un proceso intenta acceder fuera de sus regiones mapeadas, genera page fault inmediatamente
   - No hay forma de "saltar" a la memoria de otro proceso

3. **Modo kernel vs modo usuario**:
   - Los procesos de usuario no pueden modificar sus propias tablas de páginas
   - Solo el kernel (modo privilegiado) puede modificar las tablas de páginas
   - El kernel nunca mapea regiones de un proceso a otro sin autorización explícita

4. **Memoria compartida controlada**:
   - Si dos procesos necesitan compartir memoria, deben usar mecanismos específicos del sistema (shared memory, mmap con MAP_SHARED)
   - Esto requiere permisos explícitos y mediación del kernel
   - El kernel mantiene el control sobre qué procesos pueden acceder a qué regiones compartidas

5. **Randomización (ASLR)**:
   - Address Space Layout Randomization hace que incluso si un atacante conoce la estructura de un proceso, no puede predecir dónde están las estructuras en otro proceso
   - Cada ejecución coloca código, stack, heap y bibliotecas en direcciones aleatorias

Este diseño es fundamental para la seguridad y estabilidad de sistemas operativos multiusuario y multiproceso. Un error en un programa puede causar que ese programa falle, pero no puede corromper la memoria de otros procesos o del kernel.

---

## Conclusiones

Esta práctica demostró los principios fundamentales de la gestión de memoria en sistemas operativos:

1. El espacio lógico de direcciones está organizado en regiones bien definidas (.text, .data, .bss, heap, stack)
2. El heap y el stack tienen mecanismos de gestión de vida útil completamente diferentes
3. La MMU proporciona protección de hardware esencial para la seguridad y estabilidad del sistema
4. Los page faults permiten al kernel detectar y manejar accesos inválidos a memoria
5. El aislamiento entre procesos es fundamental para la seguridad del sistema

La comprensión de estos conceptos es esencial para el desarrollo de software de sistemas, la depuración de errores de memoria y la seguridad informática.
