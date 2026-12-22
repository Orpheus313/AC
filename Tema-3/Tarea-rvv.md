# Tarea para familiarizarse con RVV

Esta tarea tiene por objeto familiarizar al alumno con el uso práctico de RVV.

## 1. Información básica RVV

### Especificación de RVV

* [Repositorio en GitHub](https://github.com/riscvarchive/riscv-v-spec/tree/master) ([pdf](https://github.com/riscvarchive/riscv-v-spec/releases/download/v1.0/riscv-v-spec-1.0.pdf), [aDoc](https://github.com/riscvarchive/riscv-v-spec/blob/master/v-spec.adoc))
* [Ejemplos](https://github.com/riscvarchive/riscv-v-spec/tree/master/example)

### Intrínsecas de RVV

* [Repositorio en GitHub](https://github.com/riscv-non-isa/rvv-intrinsic-doc) ([pdf](https://github.com/riscv-non-isa/rvv-intrinsic-doc/releases/download/v1.0-ratified/v-intrinsic-spec.pdf), [aDoc](https://github.com/riscv-non-isa/rvv-intrinsic-doc/blob/main/doc/rvv-intrinsic-spec.adoc))
* [Ejemplos](https://github.com/riscv-non-isa/rvv-intrinsic-doc/tree/main/examples)

### Blog técnico sobre RISC‑V (recomendable)

* https://fprox.substack.com
  * [Vector RISC‑V en pocas palabras](https://fprox.substack.com/p/risc-v-vector-in-a-nutshell)
  * [Taxonomía de las extensiones vectoriales de RISC‑V](https://fprox.substack.com/p/taxonomy-of-risc-v-vector-extensions)

## 2. “RISC‑V In a Nutshell” (RVVIAN)

*RISC-V In a Nutshell (RVVIAN)* es un minicurso práctico, de código abierto, creado por Nicolas Brunie para enseñar los fundamentos de la extensión vectorial de RISC-V (RVV). El curso se basa en un repositorio de ejemplos guiados que se compilan y ejecutan dentro de un contenedor Docker preparado con la toolchain adecuada.

### [Ejemplos](https://github.com/nibrunie/rvv-examples/)

* [crc](https://github.com/nibrunie/rvv-examples/tree/main/src/crc)
* [matrix_transpose](https://github.com/nibrunie/rvv-examples/tree/main/src/matrix_transpose)
* [polynomial_mult](https://github.com/nibrunie/rvv-examples/tree/main/src/polynomial_mult)
* [reduction](https://github.com/nibrunie/rvv-examples/tree/main/src/reduction)
* [softmax](https://github.com/nibrunie/rvv-examples/tree/main/src/softmax)
* [vector_add](https://github.com/nibrunie/rvv-examples/tree/main/src/vector_add)

### Ejemplo guiado: vector-add

El repositorio de RVVIAN incluye un Dockerfile para construir un contenedor adecuado para compilar y ejecutar los ejemplos. Existen ademas imágenes Docker ya construidas en [Docker Hub](https://hub.docker.com/r/nibrunie/riscv-toolchain) lamentablemente sólo para arquitectura ARM64 (i.e. MAC ARM) y con una versión antigua del toolchain por lo que es necesario construir una imagen desde cero con las instrucciones que se proporcionan a continuación.

A continuación vamos a probar el ejemplo `vector-add`: 

1. Clona el *fork* del siguiente repositorio que contiene las correcciones necesarias para emplear la última versión de las herramientas RISC-V:

   ```sh
   git clone https://github.com/luispimo/rvv-examples
   ```

2. Construye la imagen (tarda bastante tiempo, 1-4h):

   * *¡Atención! Es necesario emplear una versión actualizada de Docker Desktop de lo contrario puede dar error de la API y disponer de 37GB de almacenamiento.*

   ```sh
   cd rvv-examples
   docker build  -t riscv:riscv-toolchain -f riscv-toolchain.Dockerfile . 
   ```

3. Ejecuta la imagen (desde directorio `rvv_examples`)

   ```sh
   docker run -ti --mount type=bind,source="$(pwd)"/,target=/home/app/ riscv:riscv-toolchain
   root@2e94e47f6b67:/home/app#
   ```
   * *¡Atención! Si se ejecuta el comando anterior desde el terminal de Windows (Cmd o Powershell) y no desde WSL usar `"%cd%"` en lugar de `"$(pwd)"`.*
4. Echa un vistazo a `src/vector_add/Makefile`:

   ```makefile
   # Makefile for RISC-V In a Nutshell course (RVVIAN) examples
   
   # RISC-V C Compiler
   # available options (the version used must support RVV intrinsics)
   # clang/llvm
   # RISCVCC=clang  --target=riscv64
   # GNU Compiler Collection (GCC)
   RISCVCC=riscv64-unknown-elf-gcc 
   
   # architectural parameters for the simulation
   # width of vector registers (VLEN)
   VLEN?=128
   
   # path to proxy-kernel (pk)
   PK_PATH=/opt/riscv/riscv64-unknown-elf/bin/pk64 
   
   # SIMULATOR
   # Available options in the Docker (uncomment one)
   SIMULATOR=spike --isa=rv64gcv_zicntr_zihpm_zvl$(VLEN)b_zve64d $(PK_PATH)
   # SIMULATOR=qemu-riscv64 -cpu rv64,v=on,vext_spec=v1.0,vlen=128,rvv_ta_all_1s=on
   
   vector_add_intrinsics.o: vector_add_intrinsics.c
   	$(RISCVCC) -O2 -march=rv64gcv -c -o $@ $^
   
   bench_vector_add: bench_vector_add.c vector_add_intrinsics.o
   	 $(RISCVCC) -O2 -march=rv64gcv $^ -o $@
   
   sim_bench_vector_add: bench_vector_add
   	$(SIMULATOR) $^
   
   clean:
   	rm -f *.o bench_vector_add 
   
   .PHONY: sim_bench_vector_add clean
   ```

5. Examina el código de la función `vector_add()`:

   ```c
   void vector_add(float *dst,
                   float *lhs,
                   float *rhs,
                   size_t avl)
   {
       for (size_t vl; avl > 0; avl -= vl, lhs += vl, rhs += vl, dst += vl)
       {
           // compute loop body vector length from avl
           // (application vector length)
           vl = __riscv_vsetvl_e32m1(avl);
           // loading operands
           vfloat32m1_t vec_src_lhs = __riscv_vle32_v_f32m1(lhs, vl);
           vfloat32m1_t vec_src_rhs = __riscv_vle32_v_f32m1(rhs, vl);
           // actual vector addition
           vfloat32m1_t vec_acc = __riscv_vfadd_vv_f32m1(vec_src_lhs,
                                                         vec_src_rhs,
                                                         vl);
           // storing results
           __riscv_vse32_v_f32m1(dst, vec_acc, vl);
       }
   }
   ```

6. Compila y ejecuta la simulación con las opciones por defecto (desde dentro del contenedor):

   ```sh
   root@2e94e47f6b67:/home/app/# cd src/vector_add
   root@2e94e47f6b67:/home/app/# make sim_bench_vector_add
   riscv64-unknown-elf-gcc  -O2 -march=rv64gcv -c -o vector_add_intrinsics.o vector_add_intrinsics.c
   riscv64-unknown-elf-gcc  -O2 -march=rv64gcv bench_vector_add.c vector_add_intrinsics.o -o bench_vector_add
   spike --isa=rv64gcv_zicntr_zihpm_zvl128b_zve64d /opt/riscv/riscv64-unknown-elf/bin/pk64  bench_vector_add
   vector_add_intrinsics used 2825 instruction(s) to evaluate 1024 element(s).
   ```

## 3. RVV SAXPY

Aprovecharemos la imagen Docker anterior para estudiar los ejemplos de referencia proporcionados por RISC-V, empezando por el clásico ejemplo SAXPY cuyo fuente adaptado se ha incorporado al *fork* del repositorio (`src/saxpy`).

### Versión en ensamblador

Ref.: [Ejemplo SAXPY de RVV](https://github.com/riscv/riscv-v-spec/blob/master/example/saxpy.s)

```assembly
    .text
    .balign 4
    .global saxpy
# void
# saxpy(size_t n, const float a, const float *x, float *y)
# {
#   size_t i;
#   for (i=0; i<n; i++)
#     y[i] = a * x[i] + y[i];
# }
#
# register arguments:
#     a0      n
#     fa0     a
#     a1      x
#     a2      y

saxpy:
    vsetvli a4, a0, e32, m8, ta, ma
    vle32.v v0, (a1)
    sub a0, a0, a4
    slli a4, a4, 2
    add a1, a1, a4
    vle32.v v8, (a2)
    vfmacc.vf v8, fa0, v0
    vse32.v v8, (a2)
    add a2, a2, a4
    bnez a0, saxpy
    ret
```

### Versión con intrínsecas

Ref.: [Ejemplo SAXPY con intrínsecos RVV](https://github.com/riscv-non-isa/rvv-intrinsic-doc/blob/main/examples/rvv_saxpy.c)

```c
#include <riscv_vector.h>
#include <stddef.h>
#include <stdio.h>
#include <math.h>

#define N 31

float input[N] = {-0.4325648115282207, -1.6655843782380970, 0.1253323064748307,
                  0.2876764203585489,  -1.1464713506814637, 1.1909154656429988,
                  1.1891642016521031,  -0.0376332765933176, 0.3272923614086541,
                  0.1746391428209245,  -0.1867085776814394, 0.7257905482933027,
                  -0.5883165430141887, 2.1831858181971011,  -0.1363958830865957,
                  0.1139313135208096,  1.0667682113591888,  0.0592814605236053,
                  -0.0956484054836690, -0.8323494636500225, 0.2944108163926404,
                  -1.3361818579378040, 0.7143245518189522,  1.6235620644462707,
                  -0.6917757017022868, 0.8579966728282626,  1.2540014216025324,
                  -1.5937295764474768, -1.4409644319010200, 0.5711476236581780,
                  -0.3998855777153632};

float output_golden[N] = {
    1.7491401329284098,  0.1325982188803279,  0.3252281811989881,
    -0.7938091410349637, 0.3149236145048914,  -0.5272704888029532,
    0.9322666565031119,  1.1646643544607362,  -2.0456694357357357,
    -0.6443728590041911, 1.7410657940825480,  0.4867684246821860,
    1.0488288293660140,  1.4885752747099299,  1.2705014969484090,
    -1.8561241921210170, 2.1343209047321410,  1.4358467535865909,
    -0.9173023332875400, -1.1060770780029008, 0.8105708062681296,
    0.6985430696369063,  -0.4015827425012831, 1.2687512030669628,
    -0.7836083053674872, 0.2132664971465569,  0.7878984786088954,
    0.8966819356782295,  -0.1869172943544062, 1.0131816724341454,
    0.2484350696132857};

float output[N] = {
    1.7491401329284098,  0.1325982188803279,  0.3252281811989881,
    -0.7938091410349637, 0.3149236145048914,  -0.5272704888029532,
    0.9322666565031119,  1.1646643544607362,  -2.0456694357357357,
    -0.6443728590041911, 1.7410657940825480,  0.4867684246821860,
    1.0488288293660140,  1.4885752747099299,  1.2705014969484090,
    -1.8561241921210170, 2.1343209047321410,  1.4358467535865909,
    -0.9173023332875400, -1.1060770780029008, 0.8105708062681296,
    0.6985430696369063,  -0.4015827425012831, 1.2687512030669628,
    -0.7836083053674872, 0.2132664971465569,  0.7878984786088954,
    0.8966819356782295,  -0.1869172943544062, 1.0131816724341454,
    0.2484350696132857};

void saxpy_golden(size_t n, const float a, const float *x, float *y) {
  for (size_t i = 0; i < n; ++i) {
    y[i] = a * x[i] + y[i];
  }
}

#ifdef INTRINSICS
void saxpy_vec(size_t n, const float a, const float *x, float *y) {
  for (size_t vl; n > 0; n -= vl, x += vl, y += vl) {
    vl = __riscv_vsetvl_e32m8(n);
    vfloat32m8_t vx = __riscv_vle32_v_f32m8(x, vl);
    vfloat32m8_t vy = __riscv_vle32_v_f32m8(y, vl);
    __riscv_vse32_v_f32m8(y, __riscv_vfmacc_vf_f32m8(vy, a, vx, vl), vl);
  }
}
#else
// reference https://github.com/riscv/riscv-v-spec/blob/master/example/saxpy.s
void saxpy_vec(size_t n, float a, const float *x, float *y);
#endif

int fp_eq(float reference, float actual, float relErr)
{
  // if near zero, do absolute error instead.
  float absErr = relErr * ((fabsf(reference) > relErr) ? fabsf(reference) : relErr);
  return fabsf(actual - reference) < absErr;
}

int main() {
  saxpy_golden(N, 55.66, input, output_golden);
  saxpy_vec(N, 55.66, input, output);
  int pass = 1;
  for (int i = 0; i < N; i++) {
    if (!fp_eq(output_golden[i], output[i], 1e-6)) {
      printf("fail, %f=!%f\n", output_golden[i], output[i]);
      pass = 0;
    }
  }
  if (pass)
    printf("pass\n");
  return (pass == 0);
}
```

### Compilación y ejecución

#### Makefile

```makefile
# Makefile based on RISC-V In a Nutshell course (RVVIAN) examples

# RISC-V C Compiler
# available options (the version used must support RVV intrinsics)
# GNU Compiler Collection (GCC)
RISCVCC=riscv64-unknown-elf-gcc
CFLAGS=-O2 -march=rv64gcv

# architectural parameters for the simulation
# width of vector registers (VLEN)
VLEN?=128

# path to proxy-kernel (pk)
PK_PATH=/opt/riscv/riscv64-unknown-elf/bin/pk64

# SIMULATOR
# Available options in the Docker (uncomment one)
SIMULATOR=spike --isa=rv64gcv_zicntr_zihpm_zvl$(VLEN)b_zve32f $(PK_PATH)

# Version (uncomment one)
# Assembler version:
OBJS=vector_saxpy.o saxpy_vec.o
# Intrinsics version:
#OBJS=vector_saxpy.o
#CFLAGS+= -DINTRINSICS

# Rules
all: sim_vector_saxpy

saxpy_vec.o: saxpy_vec.s
	 $(RISCVCC) $(CFLAGS) $^ -c

vector_saxpy.o: vector_saxpy.c
	 $(RISCVCC) $(CFLAGS) $^ -c

vector_saxpy: $(OBJS)
	 $(RISCVCC) $(CFLAGS) $(OBJS) -o $@

sim_vector_saxpy: vector_saxpy
	$(SIMULATOR) $^

clean:
	rm -f *.o vector_saxpy

.PHONY: sim_vector_saxpy clean
```

#### Compilación y ejecución:

```sh
root@2e94e47f6b67:/home/app/src/saxpy# make
riscv64-unknown-elf-gcc -O2 -march=rv64gcv vector_saxpy.c -c
riscv64-unknown-elf-gcc -O2 -march=rv64gcv saxpy_vec.s -c
riscv64-unknown-elf-gcc -O2 -march=rv64gcv vector_saxpy.o saxpy_vec.o -o vector_saxpy
spike --isa=rv64gcv_zicntr_zihpm_zvl128b_zve32f /opt/riscv/riscv64-unknown-elf/bin/pk64 vector_saxpy
pass
```

## 4. Ejercicios

### A. Contar las instrucciones retiradas

Basándote en el código [`bench_vector_add.c`](https://github.com/nibrunie/rvv-examples/blob/main/src/vector_add/bench_vector_add.c): imprime el número de instrucciones retiradas y compara el número de instrucciones de las versiones de SAXPY en ensamblador e intrínsecas.

### B. Cambiar VLEN

Para los códigos anteriores, cambia el VLEN y analiza los resultados.

### C. Analizar otros ejemplos

Prueba algunos otros ejemplos de los repositorios de referencia y analízalos detenidamente:

* [Ejemplos RVV](https://github.com/riscvarchive/riscv-v-spec/tree/master/example)
* [Ejemplos de intrínsecas RVV](https://github.com/riscv-non-isa/rvv-intrinsic-doc/tree/main/examples)
* [RVVIAN](https://github.com/nibrunie/rvv-examples/) (opcional)
