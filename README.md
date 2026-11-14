# tarea-openmp-ventas
# Tarea: Procesamiento paralelo con OpenMP

## Descripción

Aplicación en C++ que procesa un archivo de ventas de Chile, Colombia y Ecuador, consulta los tipos de cambio diarios a través de una API autenticada, convierte los montos locales a USD y genera un resumen de ventas por cliente y país usando OpenMP.

## Requisitos previos

Para compilar y ejecutar este programa se necesita GCC 14.2.0 o superior, OpenMP (libgomp), libcurl y nlohmann/json. En Windows se recomienda usar MSYS2 para instalar todas las dependencias y luego agregar la ruta de MSYS2 al Path del sistema para que el compilador sea accesible desde la terminal.

## Compilación

El programa se compila utilizando el compilador g++ con las banderas para habilitar OpenMP y enlazar la librería curl.

## Configuración de credenciales

El programa lee las credenciales de la API desde variables de entorno, por lo que no es necesario modificar el código. Se deben definir las variables API_EMAIL y API_RUT antes de ejecutar el programa, tanto en PowerShell como en Linux o macOS.

## Archivo de entrada

El programa espera un archivo llamado ventas.csv en la raíz del proyecto. Este archivo no se incluye en el repositorio y debe ser descargado desde el enlace proporcionado por el docente. El archivo debe estar separado por punto y coma y contener comillas, con los campos de país, cliente, boleta, fecha y monto.

## Ejecución

Una vez compilado y con el archivo de entrada en su lugar, el programa se ejecuta desde la línea de comandos.

## Salida

El programa genera un archivo llamado resumen_ventas_usd.csv que contiene los totales en USD agrupados por país e identificador de cliente.

## Estrategia de paralelización con OpenMP

El bucle principal se paraleliza utilizando la directiva parallel for con planificación dinámica. La caché de tasas es compartida y se protege con una sección crítica para evitar condiciones de carrera. Los acumuladores son locales por hilo para evitar contención en la suma. Al final, los acumuladores locales se combinan en un mapa global.

## Política de manejo de errores

Los registros inválidos se escriben en la consola y se ignoran. Las boletas duplicadas se detectan y se ignoran. Si la API no tiene tasa para una fecha, se busca hacia atrás hasta 7 días. Si no se encuentra, la venta se ignora y se registra el error.

## Análisis de rendimiento

Se probó con una muestra de 100,000 ventas y distintos números de hilos. Los tiempos obtenidos fueron: con 1 hilo 5.346 segundos, con 2 hilos 5.202 segundos, con 4 hilos 4.931 segundos y con 8 hilos 4.813 segundos. El speedup es modesto porque el cuello de botella principal son las consultas a la API, que son secuenciales por la caché con sección crítica. La parte de cálculo es muy rápida en comparación. Con un archivo más grande o menos consultas a la API, el speedup sería mayor.

## Registro de participación

Camilo Araya: desarrollo del código, pruebas, análisis de rendimiento y documentación.

## Observaciones

No se hardcodean tasas de cambio ni tokens. El token JWT se obtiene una vez al inicio y se reutiliza. El programa está diseñado para procesar el archivo completo, pero las pruebas de rendimiento se hicieron con una muestra representativa de 100,000 líneas. Para usar distintos números de hilos se puede configurar la variable de entorno OMP_NUM_THREADS antes de ejecutar el programa.
