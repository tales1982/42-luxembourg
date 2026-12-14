# ft_ping

Reimplementação do `ping` em C, tendo como referência o `ping` do **inetutils-2.0**
(`ping -V`). Envia pacotes ICMP ECHO_REQUEST por um raw socket e mostra o tempo
de ida e volta (RTT) de cada resposta, mais as estatísticas no final.

## Requisitos

- Linux (o subject pede uma VM Debian >= 7.0)
- `cc` e `make`
- **root** (ou `sudo`) para executar: o raw socket ICMP exige privilégio

## Compilar

```bash
make        # gera o binário ./ft_ping
make clean  # apaga obj/
make fclean # apaga obj/ e ./ft_ping
make re     # fclean + make
```

O projeto compila com `-Wall -Wextra -Werror`.

## Executar

```bash
sudo ./ft_ping 8.8.8.8          # IPv4
sudo ./ft_ping google.com       # hostname / FQDN (resolvido uma vez, sem DNS reverso nas respostas)
sudo ./ft_ping -c 4 127.0.0.1   # para depois de 4 pacotes
./ft_ping -?                    # ajuda (não precisa de root)
```

Para parar, use **Ctrl+C**: as estatísticas aparecem no final, como no ping original.

Sem root o programa termina com `ft_ping: socket: Operation not permitted`.

## Opções

### Obrigatórias

| Opção | Descrição |
|---|---|
| `-v`, `--verbose` | Modo verboso: mostra o id do pacote na primeira linha e, em cada erro ICMP (ex.: *Time to live exceeded*), o dump do cabeçalho IP/ICMP do pacote original. O erro não interrompe o programa |
| `-?`, `--help` | Mostra a ajuda |

### Bônus

| Opção | Descrição |
|---|---|
| `-c`, `--count=N` | Para depois de enviar N pacotes |
| `-i`, `--interval=N` | Espera N segundos entre os envios (padrão 1) |
| `-f`, `--flood` | Flood: envia o mais rápido possível, imprime `.` por envio e apaga um por resposta |
| `-l`, `--preload=N` | Envia N pacotes de uma vez antes de entrar no ritmo normal |
| `-n`, `--numeric` | Não resolve endereços (o ft_ping já nunca faz DNS reverso) |
| `-w`, `--timeout=N` | Encerra depois de N segundos, aconteça o que acontecer |
| `-W`, `--linger=N` | Segundos de espera por uma resposta (padrão 10) |
| `-p`, `--pattern=HEX` | Preenche os dados do pacote com o padrão hexadecimal (até 16 bytes), ex.: `-p ff00` |
| `-r`, `--ignore-routing` | Envia direto para um host da rede local (`SO_DONTROUTE`) |
| `-s`, `--size=N` | Envia N bytes de dados (padrão 56, máximo 65399) |
| `-T`, `--tos=N` | Define o Type of Service (0-255) |
| `--ttl=N` | Define o Time To Live (1-255) |
| `-q`, `--quiet` | Mostra só a linha inicial e as estatísticas |
| `--usage` | Mostra a sintaxe resumida |

## Exemplos para a avaliação

```bash
# Erro de TTL: o pacote morre no primeiro roteador; com -v aparece o dump do cabeçalho
sudo ./ft_ping -v --ttl=1 8.8.8.8

# Comparar com o ping de referência (inetutils-2.0)
ping -V
sudo ./ft_ping -c 3 localhost
ping -c 3 localhost

# Host inexistente / argumentos inválidos
./ft_ping host.que.nao.existe
./ft_ping -s abc 8.8.8.8
./ft_ping                       # missing host operand (código de saída 64)

# Bônus
sudo ./ft_ping -f -c 1000 127.0.0.1
sudo ./ft_ping -l 5 -c 10 127.0.0.1
sudo ./ft_ping -w 3 8.8.8.8
sudo ./ft_ping -s 1000 -p ff 127.0.0.1
sudo ./ft_ping -q -c 5 127.0.0.1
```

## Estrutura

```
include/ft_ping.h   struct t_ping, constantes e protótipos
src/main.c          cria o socket, aplica opções (TTL, TOS, DONTROUTE) e roda o loop envio/recepção
src/args.c          parse das opções (getopt_long), ajuda e mensagens de erro
src/resolve.c       resolve IPv4 / hostname com getaddrinfo
src/packet.c        monta o ICMP ECHO_REQUEST (checksum, timestamp, padrão) e envia
src/recv.c          recebe e valida as respostas, imprime a linha de cada pacote e os erros (-v)
src/stats.c         min / avg / max / mdev do RTT
```
