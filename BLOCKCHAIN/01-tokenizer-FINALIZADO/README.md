# Tales42 (TL42)

An ERC-20 token deployed on the **Ethereum Sepolia testnet**, built for the 42 *Tokenizer* project.
Bonus: token ownership is held by a **2-of-3 multisig**, so no single key can mint.

## Deployment

| | |
|---|---|
| Network | Ethereum **Sepolia** testnet (chain id `11155111`) |
| Token | `Tales42`, ticker `TL42`, 18 decimals |
| Token address | `0x7465DD74A11fbE929412eb4f37b7C8ff6c2f0dcd` |
| Token on explorer | https://sepolia.etherscan.io/token/0x7465DD74A11fbE929412eb4f37b7C8ff6c2f0dcd |
| MultiSig42 address (bonus) | `0x9f4011BdD60CF1C9F68DB44D2498bB28Ae260220` (2-of-3, owner of the token) |
| MultiSig42 on explorer | https://sepolia.etherscan.io/address/0x9f4011BdD60CF1C9F68DB44D2498bB28Ae260220 |

### On-chain proof of the multisig (bonus)

Minting 42 TL42 through MultiSig42 on Sepolia:

| Step | Transaction |
|---|---|
| Ownership of the token transferred to the multisig | [`0xea82cd9c...`](https://sepolia.etherscan.io/tx/0xea82cd9ccff57582c7fa78b3e474353015cd6aa79e08c91b97549814782b396d) |
| Signer 1 proposes `mint(signer2, 42 TL42)` (1/2 confirmations) | [`0xf2a76a38...`](https://sepolia.etherscan.io/tx/0xf2a76a3886dc18672f5a99444b1d3d926c6900e13ed83fc57e0ec0811d9520e1) |
| Executing with one signature reverts with `NotEnoughConfirmations(1, 2)` | simulated with `cast call`, no transaction |
| Signer 2 confirms (2/2) | [`0x6b80a182...`](https://sepolia.etherscan.io/tx/0x6b80a182908aad93ee51c51bcab09b8b9896940be702f973677eed58fd6341e9) |
| Signer 2 executes: 42 TL42 minted | [`0x25570155...`](https://sepolia.etherscan.io/tx/0x25570155ac8e087d89ec588f9a8a843a6f3bcf26b8eb7d487c465b0f1024d48c) |

## Repository layout

```
README.md        this file: choices and reasons, addresses, network
code/            the smart contracts
  Tales42.sol      the token
  MultiSig42.sol   the multisig that owns the token (bonus)
deployment/      everything needed to test and deploy (a Foundry project)
  foundry.toml     compiler config; reads contracts from ../code
  script/          deployment scripts
  test/            Solidity tests
  lib/             dependencies (forge-std, OpenZeppelin)
  broadcast/       records of the real deployment transactions
  .env.example     variables needed to deploy
documentation/   how the token works and how to use it
```

## Choices and reasons

**Name `Tales42`, ticker `TL42`.** The subject requires "42" in the name; the ticker is short and unique.

**Blockchain: Ethereum Sepolia testnet.** Sepolia is Ethereum's main public testnet, with test ETH available from free
faucets and contracts visible on Etherscan. A testnet means no real money is used. BNB Smart Chain Testnet (the subject's
partner chain) was considered first, but its faucets require a real BNB balance on mainnet; since BSC is EVM compatible,
the exact same contracts could be deployed there unchanged.

**Standard: ERC-20.** It is Ethereum's fungible token standard (BEP-20 on BSC is the same interface),
so every wallet and explorer understands the token.

**Language: Solidity.** It is the native language of EVM chains.

**Library: OpenZeppelin Contracts v5.7.0.** Instead of re-implementing the standard, the token inherits audited,
widely used contracts (`ERC20`, `ERC20Burnable`, `Ownable`). Less custom code means fewer places for bugs.

**Tooling: Foundry** (`forge`, `cast`, `anvil`). The subject lists Remix, Truffle and Hardhat as examples; Foundry was
chosen because tests and deployment scripts are written in Solidity too, deployments are reproducible scripts, and
`cast` makes it easy to demonstrate the token from the command line.

**Security choices**

- Only the owner can `mint` (`Ownable` + `onlyOwner`); any other account gets `OwnableUnauthorizedAccount`.
- Hard cap: `MAX_SUPPLY` = 42,000,000 TL42. Not even the owner can mint above it.
- Holders can only burn their own tokens (`ERC20Burnable`).
- Bonus: ownership is transferred to `MultiSig42`, so minting needs 2 of 3 signers.
- Private keys are stored in Foundry's encrypted keystore, never in the repository; `.env` is git-ignored.

## Quick start

Requires [Foundry](https://book.getfoundry.sh/getting-started/installation).

Dependencies (`deployment/lib/`) are not committed; install them once, then build and test:

```bash
cd deployment
forge install foundry-rs/forge-std OpenZeppelin/openzeppelin-contracts@v5.7.0 --no-git
forge build
forge test            # 14 tests: token behaviour, privileges, supply cap, multisig
```

Deploying and using the token: see [documentation/](documentation/).
