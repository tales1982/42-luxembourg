# SnowCrash — Level13 Walkthrough (Metodologia)

## Objetivo

Burlar uma verificação de UID em um binário que só imprime o token se `getuid()` retornar um valor específico (`4242`).

Conceitos:

- análise de binário ELF com `strings`
- `getuid()` vs UID real
- sobrescrita de função de libc com `LD_PRELOAD`
- por que `LD_PRELOAD` funciona em uma cópia (sem SUID)

---

## Reconhecimento

```bash
ls -la            # -rwsr-sr-x 1 flag13 level13 level13
./level13
```

```
UID 2013 started us but we we expect 4242
```

```bash
strings ./level13
```

```
getuid
UID %d started us but we we expect %d
your token is %s
```

O binário faz algo como:

```c
if (getuid() != 4242) {
    printf("UID %d started us but we we expect %d\n", getuid(), 4242);
    return 1;
}
printf("your token is %s\n", token);   // token impresso pelo proprio binario
```

---

## A vulnerabilidade

O token é impresso pelo **próprio binário** quando `getuid() == 4242`. Ele não depende de privilégio de `flag13` para computar/imprimir o token — só da checagem de UID. Logo, não precisamos nem do SUID: basta fazer `getuid()` retornar `4242`.

`LD_PRELOAD` em um binário SUID é ignorado (secure-execution). Mas uma **cópia** do binário perde o bit SUID e roda como `level13` — aí `LD_PRELOAD` é respeitado.

---

## Exploração

```bash
cd /tmp
cp /home/user/level13/level13 ./l13          # copia perde o SUID
printf 'int getuid(void){return 4242;}\n' > g.c
gcc -shared -fPIC -o g.so g.c
LD_PRELOAD=/tmp/g.so ./l13
```

Resultado:

```
your token is 2A31L79asukciNyi8uppkEuSx
```

---

## Token obtido

**Token (level14):** `2A31L79asukciNyi8uppkEuSx`

---

## Conceito aprendido

Segredos nunca devem ficar embutidos num binário protegido apenas por uma checagem de `getuid()`: a verificação é trivial de burlar quando o segredo já está no próprio executável e não exige privilégio real para ser revelado.
