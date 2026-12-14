# MultiSig42 (bonus)

## Why

With a single owner key, whoever holds that key can mint up to 42,000,000 TL42. MultiSig42 removes that single point
of failure: it becomes the token owner, and any owner action needs **2 confirmations out of 3 signers**.

```
Signer 1 ─┐
Signer 2 ─┼──▶  MultiSig42 (2 of 3)  ──owner──▶  Tales42.mint() / transferOwnership()
Signer 3 ─┘
```

## How it works

| Function | Who | Effect |
|---|---|---|
| `submitTransaction(target, value, data)` | a signer | stores a proposal and counts the proposer's confirmation; returns its id |
| `confirmTransaction(id)` | a signer | adds the caller's confirmation (once per signer) |
| `revokeConfirmation(id)` | a signer | withdraws the caller's confirmation before execution |
| `executeTransaction(id)` | a signer | runs the call once confirmations ≥ `requiredConfirmations` |
| `transactions(id)`, `hasConfirmed(id, signer)`, `getSigners()`, `getTransactionCount()` | anyone | read state |

`data` is any ABI-encoded call, so the multisig can call any owner function of the token (`mint`,
`transferOwnership`, ...).

Safety rules enforced by the contract:

- Signers are fixed at deployment: no `address(0)`, no duplicates, `1 ≤ required ≤ number of signers`.
- Only signers can act (`NotSigner`); each signer confirms a proposal once (`AlreadyConfirmed`).
- Execution needs enough confirmations (`NotEnoughConfirmations(current, required)`).
- A proposal runs once: it is marked executed **before** the external call (checks-effects-interactions), which also
  blocks reentrancy (`AlreadyExecuted`).
- If the target call fails, the whole execution reverts (`ExecutionFailed`) and the proposal stays pending.

## Deployment

Create two more test wallets and give them a little Sepolia ETH for gas:

```bash
cast wallet new && cast wallet import signer2 --interactive
cast wallet new && cast wallet import signer3 --interactive
cast send $(cast wallet address --account signer2) --value 0.01ether --rpc-url sepolia --account deployer
cast send $(cast wallet address --account signer3) --value 0.01ether --rpc-url sepolia --account deployer
```

Fill `TOKEN_ADDRESS`, `SIGNER_1` (deployer), `SIGNER_2`, `SIGNER_3` in `deployment/.env`, then, as the current token
owner:

```bash
source .env
forge script script/DeployMultiSig42.s.sol --rpc-url sepolia --account deployer --broadcast --verify \
  --gas-estimate-multiplier 1000 --retries 10 --delay 15
```

The script deploys MultiSig42 and calls `transferOwnership(multisig)` on the token.

## Demo: minting 42 TL42 with two signatures

```bash
export RPC=sepolia
export TOKEN=0xTokenAddress
export MULTISIG=0xMultisigAddress
export FRIEND=0xAnotherAddress
DATA=$(cast calldata "mint(address,uint256)" $FRIEND $(cast to-wei 42))

# 1. signer 1 proposes (proposal id 0, 1 confirmation)
cast send $MULTISIG "submitTransaction(address,uint256,bytes)" $TOKEN 0 $DATA --rpc-url $RPC --account deployer

# 2. executing now fails: NotEnoughConfirmations(1, 2)
cast call $MULTISIG "executeTransaction(uint256)" 0 --rpc-url $RPC --from $(cast wallet address --account deployer)

# 3. signer 2 confirms, then executes
cast send $MULTISIG "confirmTransaction(uint256)" 0 --rpc-url $RPC --account signer2
cast send $MULTISIG "executeTransaction(uint256)" 0 --rpc-url $RPC --account signer2

# 4. check
cast call $TOKEN "balanceOf(address)(uint256)" $FRIEND --rpc-url $RPC    # 42 TL42
cast call $TOKEN "owner()(address)" --rpc-url $RPC                       # the multisig

# 5. the former owner can no longer mint alone (reverts)
cast call $TOKEN "mint(address,uint256)" $FRIEND 1 --rpc-url $RPC --from $(cast wallet address --account deployer)
```
