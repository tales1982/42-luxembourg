# Tales42 (TL42) whitepaper

## Purpose

Tales42 is an educational ERC-20 token created for the 42 *Tokenizer* project. It demonstrates how a fungible token
is defined, deployed on a public blockchain and governed securely. It lives on a **testnet** and has no monetary value.

## Token facts

| Property | Value |
|---|---|
| Name / ticker | Tales42 / TL42 |
| Standard | ERC-20 |
| Network | Ethereum Sepolia testnet (chain id 11155111) |
| Decimals | 18 (1 TL42 = 10^18 smallest units) |
| Initial supply | 1,000,000 TL42, minted to the deployer at deployment |
| Maximum supply | 42,000,000 TL42 (`MAX_SUPPLY`, enforced on every mint) |
| Minting | owner only, never above `MAX_SUPPLY` |
| Burning | any holder, own tokens only |

## Governance

1. At deployment the deployer is the owner and receives the initial supply.
2. Ownership is then transferred to **MultiSig42**, a 2-of-3 multisig contract (see [multisig.md](multisig.md)).
3. From then on, every privileged action (mint, ownership change) must be proposed by one signer and confirmed by a
   second one before it can be executed. A single stolen key cannot create tokens.

## Security model

| Risk | Mitigation |
|---|---|
| Bugs in the token logic | standard behaviour inherited from audited OpenZeppelin contracts |
| Unlimited inflation | hard cap `MAX_SUPPLY` checked on every mint |
| Unauthorised minting | `onlyOwner`; owner is a multisig |
| One compromised signer | 2 confirmations required; a signer can revoke a confirmation before execution |
| Leaked private key in the repo | keys kept in Foundry's encrypted keystore; `.env` git-ignored |

Note: `Ownable` also provides `renounceOwnership`. Calling it (through the multisig) would leave the token without an
owner forever, so no more tokens could ever be minted.
