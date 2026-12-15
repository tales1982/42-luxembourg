# wintermute — reversed structure (stripped, no source provided)

Remote forking server on port 4245 (runs as flag10). Menu:
`1)spawn 2)sever 3)inscribe 4)probe 5)merge 6)quit`.

```c
struct node { void (*fn)(); unsigned long id; char data[32]; };  // malloc(0x30)
static struct node *nodes[16];      // @ 0x4060
static unsigned int  seq;           // @ 0x4048
static void (*g_merge)(void);       // @ 0x4040  (called by merge)
```

Key addresses (offsets, PIE):
- default node fn : 0x1389   (leaked by probe -> PIE base)
- win()           : 0x14bd   (system("/bin/sh"))
- g_merge target  : 0x4040   (16-aligned)

Commands:
- spawn(i)    : nodes[i]=malloc(0x30); fn=default; id=seq++; zero data.
- sever(i)    : free(nodes[i]) **without nulling** -> UAF.
- inscribe(i) : read(fd, nodes[i], min(n,0x30)) -> writes from the node BASE.
- probe(i)    : write(fd, nodes[i], 0x30) -> 48-byte leak.
- merge()     : call *g_merge.
