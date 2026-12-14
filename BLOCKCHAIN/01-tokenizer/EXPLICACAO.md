# Tokenizer — Explicação do projeto

> Projeto Web3 da 42 em parceria com a BNB Chain (subject v1.2).
> Objetivo: **criar o seu próprio token** numa blockchain pública de **teste**.

## 1. O que é o projeto

Você vai escrever um **smart contract** (contrato inteligente) que cria um token
digital, publicá-lo (fazer o *deploy*) numa **testnet** e documentar tudo.

Um **token** é um ativo digital que vive dentro de uma blockchain. Ele pode
representar uma moeda, pontos, um direito de voto, uma obra de arte etc. O
contrato guarda quem tem quanto e define as regras de transferência.

**Nenhum dinheiro real é usado.** As testnets (ex.: BNB Smart Chain Testnet,
Ethereum Sepolia) têm moedas de teste gratuitas obtidas num *faucet*, usadas só
para pagar o *gas* (taxa) das transações.

## 2. Conceitos importantes

| Conceito | O que significa |
|---|---|
| **Blockchain** | Registro público e distribuído de transações, que ninguém consegue alterar depois de gravado. |
| **Smart contract** | Programa que roda na blockchain. Depois de publicado, o código não muda. |
| **Token** | Ativo criado por um smart contract que segue um padrão. |
| **ERC-20 / BEP-20** | Padrões de token fungível (Ethereum / BNB Chain). Definem `totalSupply`, `balanceOf`, `transfer`, `approve`, `transferFrom`, `allowance` e os eventos `Transfer` e `Approval`. BEP-20 é praticamente igual ao ERC-20. |
| **Testnet** | Cópia da rede real com moedas sem valor, para testes. |
| **Faucet** | Site que dá moedas de teste de graça. |
| **Gas** | Taxa paga para executar uma transação. |
| **Ticker** | Símbolo curto do token (ex.: `BTC`, `ETH`). |
| **Explorer** | Site para ver contratos e transações (ex.: bscscan, etherscan). |
| **Owner / privilégios** | Quem pode chamar funções sensíveis (ex.: `mint`). Tem de ser controlado com cuidado. |
| **Multisig** | Carteira/contrato que exige várias assinaturas para executar uma ação. |

## 3. Parte obrigatória

1. **Nome do token**: livre, mas **tem que conter "42"** (ex.: `Tales42`). Nada ofensivo.
2. **Escolher a blockchain** e **respeitar o padrão dela** (ERC-20 na Ethereum,
   BEP-20 na BSC).
3. **Linguagem e ferramentas** da plataforma escolhida. Normalmente:
   Solidity + Remix, Hardhat ou Truffle (o subject cita essas ferramentas).
4. **Pasta `code/`**: o código do token, **bem comentado**, com nomes de
   variáveis e funções claros. **Haverá code review na avaliação.**
5. **Segurança**: pensar em *ownership* e privilégios (quem pode emitir
   tokens, pausar, transferir a posse etc.).
6. **Pasta de deploy** (nome livre, ex.: `deployment/`): tudo o que é preciso
   para publicar o token (scripts, configuração).
7. **Publicar numa blockchain pública (testnet)**, definir o **ticker** e
   mostrar o contrato num explorer (bscscan, blockscan...).
8. **Informar no repositório** o **endereço do contrato** e a **rede usada**.
9. **Pasta `documentation/`**: documentação clara de como o token funciona e do
   que é preciso para usá-lo (pode ser um *whitepaper*). **É avaliada.**
10. **`README.md`** na raiz explicando **as escolhas feitas e o porquê**
    (blockchain, linguagem, ferramentas, padrão, nome...).
11. Vídeo demo: **opcional**, não dá nota extra. Se fizer, coloque só o link.

### Estrutura esperada

```
.
├── README.md
├── code/
├── deployment/
└── documentation/
```

## 4. Parte bônus — Multisig

Implementar um sistema de **multiassinatura**: uma ação sensível (ex.: mint,
transferência de alto valor, troca de owner) só é executada depois que **N de M
assinantes autorizados** aprovarem. Você define quantas assinaturas são
necessárias e quem pode assinar. O bônus tem de estar **integrado ao token** da
parte obrigatória.

> O bônus só é avaliado se a parte obrigatória estiver **perfeita**.

## 5. Caminho sugerido

1. Criar uma carteira (ex.: MetaMask) **só para testes** e adicionar a testnet.
2. Pegar moedas de teste num faucet.
3. Escrever o contrato em Solidity (pode usar a base auditada da OpenZeppelin
   `ERC20` + `Ownable`).
4. Testar localmente (Hardhat) ou no Remix.
5. Fazer o deploy na testnet e verificar o contrato no explorer.
6. Demonstrar: consultar saldo, transferir, `approve`/`transferFrom`, e mostrar
   que uma conta sem privilégio **não** consegue chamar funções de owner.
7. Escrever `README.md` e `documentation/`.
8. (Bônus) Adicionar o multisig.

## 6. Cuidados

- **Nunca** coloque chave privada ou *seed phrase* no repositório. Use um
  arquivo `.env` (já está no `.gitignore`).
- Use apenas carteiras e moedas de **teste**.
- Comente o código e use nomes explícitos: a avaliação inclui code review.
- Confira o nome das pastas e arquivos antes de entregar.
