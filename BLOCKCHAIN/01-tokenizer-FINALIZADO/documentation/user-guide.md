# Using Tales42

## What you need

- A wallet on the Ethereum Sepolia testnet (MetaMask, or a Foundry keystore for the command line).
- A little Sepolia ETH for gas, from a faucet such as https://cloud.google.com/application/web3/faucet/ethereum/sepolia.
- The token address (see the main [README](../README.md)).

## Add TL42 to MetaMask

1. Select the **Sepolia** network (enable *Show test networks* in MetaMask settings if it is hidden).
2. *Import tokens* → paste the token address. Symbol `TL42` and decimals `18` are filled in automatically.

## Functions

| Function | Who can call | What it does |
|---|---|---|
| `name()`, `symbol()`, `decimals()` | anyone (read) | `Tales42`, `TL42`, `18` |
| `totalSupply()` | anyone (read) | tokens in existence |
| `MAX_SUPPLY()` | anyone (read) | 42,000,000 × 10^18 |
| `balanceOf(account)` | anyone (read) | balance of `account` |
| `allowance(owner, spender)` | anyone (read) | how much `spender` may still move for `owner` |
| `owner()` | anyone (read) | current owner (the multisig, after the bonus setup) |
| `transfer(to, amount)` | any holder | sends own tokens; emits `Transfer` |
| `approve(spender, amount)` | any holder | lets `spender` move up to `amount`; emits `Approval` |
| `transferFrom(from, to, amount)` | an approved spender | moves `from`'s tokens within the allowance |
| `burn(amount)` | any holder | destroys own tokens |
| `burnFrom(account, amount)` | an approved spender | destroys `account`'s tokens within the allowance |
| `mint(to, amount)` | **owner only** | creates tokens; reverts with `MaxSupplyExceeded` above the cap |
| `transferOwnership(newOwner)` | **owner only** | hands over the owner role |
| `renounceOwnership()` | **owner only** | removes the owner forever (no more minting) |

Errors you may see: `OwnableUnauthorizedAccount(account)` (selector `0x118cdaa7`) when a non-owner calls an owner
function; `ERC20InsufficientBalance`, `ERC20InsufficientAllowance`; `MaxSupplyExceeded(requested, max)`.

## Command line examples (Foundry `cast`)

Amounts have 18 decimals: `$(cast to-wei 100)` means 100 TL42.

```bash
export RPC=https://ethereum-sepolia-rpc.publicnode.com
export TOKEN=0xTokenAddress
export FRIEND=0xAnotherAddress

# read
cast call $TOKEN "symbol()(string)" --rpc-url $RPC
cast call $TOKEN "balanceOf(address)(uint256)" $FRIEND --rpc-url $RPC

# transfer 100 TL42
cast send $TOKEN "transfer(address,uint256)" $FRIEND $(cast to-wei 100) --rpc-url $RPC --account deployer

# approve, then check the allowance
cast send $TOKEN "approve(address,uint256)" $FRIEND $(cast to-wei 50) --rpc-url $RPC --account deployer
cast call $TOKEN "allowance(address,address)(uint256)" $(cast wallet address --account deployer) $FRIEND --rpc-url $RPC

# burn 1 TL42
cast send $TOKEN "burn(uint256)" $(cast to-wei 1) --rpc-url $RPC --account deployer

# a non-owner trying to mint is rejected (simulation, costs nothing)
cast call $TOKEN "mint(address,uint256)" $FRIEND 1 --rpc-url $RPC --from $FRIEND
```

Minting after the bonus setup goes through the multisig: see [multisig.md](multisig.md).
