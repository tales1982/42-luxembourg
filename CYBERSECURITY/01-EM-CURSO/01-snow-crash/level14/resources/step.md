# SnowCrash — Level14 Walkthrough (Metodologia — nível final)

## Objetivo

Obter o **token final** derrotando as proteções do próprio `/bin/getflag`: detecção de `LD_PRELOAD` e anti-debug via `ptrace`.

Conceitos:

- engenharia reversa de binário não-stripado
- `getflag` escolhe o token conforme `getuid()` do processo
- anti-injeção (`LD_PRELOAD`) e anti-debug (`ptrace(PTRACE_TRACEME)`)
- forçar valores de retorno de funções com `gdb`

---

## Reconhecimento

A home do `level14` não tem binário — o alvo é o `/bin/getflag`.

```bash
getflag
```

```
Check flag.Here is your token :
Nope there is no token here for you sorry. Try again :)
```

```bash
file /bin/getflag     # ELF 32-bit, not stripped
strings /bin/getflag
```

```
getuid
ptrace
You should not reverse this
You are root are you that dumb ?
Nope there is no token here for you sorry. Try again :)
```

`getflag` mapeia o `getuid()` do processo para o token daquele usuário. Para o token final, precisamos que `getuid()` retorne o UID do `flag14`.

```bash
grep flag14 /etc/passwd    # flag14:x:3014:3014:...
```

→ UID do flag14 = **3014**.

---

## As proteções

1. **LD_PRELOAD** — a abordagem do level13 não funciona aqui:

   ```bash
   LD_PRELOAD=./g.so getflag
   # Injection Linked lib detected exit..
   ```

   `getflag` detecta a variável `LD_PRELOAD` e aborta.

2. **ptrace** — `getflag` chama `ptrace(PTRACE_TRACEME)` para detectar debugger. Sob `gdb`, essa chamada falha (já está sendo traçado) e o programa sai com *"You should not reverse this"*.

---

## A exploração com gdb

Dentro do `gdb` controlamos os valores de retorno das funções de libc:

- `ptrace` → forçamos retornar `0` (finge que não há debugger)
- `getuid` → forçamos retornar `3014` (UID do flag14)

Como o binário não tem símbolos de debug, o `return` do gdb precisa de **cast explícito** (`return (int)...`).

Script `exploit.gdb`:

```gdb
set pagination off
set confirm off
break ptrace
commands
  return (int)0
  continue
end
break getuid
commands
  return (int)3014
  continue
end
run
quit
```

Execução:

```bash
gdb -q -x exploit.gdb /bin/getflag
```

Saída:

```
Breakpoint 1, ... in ptrace ()
Breakpoint 2, ... in getuid ()
Check flag.Here is your token : 7QiHafiNa3HVozsaXkawuYrTstxbpABHD8CPnHJ
[Inferior 1 exited normally]
```

---

## Token final obtido

**Token final (flag14):** `7QiHafiNa3HVozsaXkawuYrTstxbpABHD8CPnHJ`

---

## Conceito aprendido

Anti-debug e anti-injeção aumentam o custo, mas não protegem um segredo que está presente no binário e é selecionado só por `getuid()`. Com controle do processo (gdb), o atacante reescreve os retornos das checagens. Proteção real exige que o segredo não esteja acessível ao contexto do atacante (ex.: serviço separado com privilégio, verificado pelo kernel).

---

## 🏁 Fim da SnowCrash

Este é o último nível. Com o token final, a cadeia completa (level00 → level14) está resolvida.
