# Deploying Tales42

All commands run inside `deployment/`, where `foundry.toml` lives.

## 1. Tools and dependencies

```bash
curl -L https://foundry.paradigm.xyz | bash && foundryup
cd deployment
forge install foundry-rs/forge-std OpenZeppelin/openzeppelin-contracts@v5.7.0 --no-git   # lib/ is not committed
forge build && forge test
```

## 2. A test wallet

Use a fresh wallet that never holds real funds. Store it in Foundry's encrypted keystore:

```bash
cast wallet new                              # prints an address and a private key
cast wallet import deployer --interactive    # paste the key, choose a password
cast wallet address --account deployer
```

Get Sepolia ETH from a faucet (e.g. https://cloud.google.com/application/web3/faucet/ethereum/sepolia) and check the balance:

```bash
cast balance $(cast wallet address --account deployer) --rpc-url https://ethereum-sepolia-rpc.publicnode.com --ether
```

## 3. Environment

```bash
cp .env.example .env     # never commit .env
# fill SEPOLIA_RPC_URL and ETHERSCAN_API_KEY (Etherscan API V2 key, https://etherscan.io/apis)
source .env
```

## 4. Rehearse locally (optional)

```bash
anvil    # in another terminal
forge script script/DeployTales42.s.sol --rpc-url http://127.0.0.1:8545 --broadcast \
  --private-key 0xac0974bec39a17e36ba4a6b4d238ff944bacb478cbed5efcae784d7bf4f2ff80   # anvil's public test key
```

## 5. Deploy and verify on Sepolia

```bash
forge script script/DeployTales42.s.sol --rpc-url sepolia --account deployer --broadcast --verify \
  --gas-estimate-multiplier 1000 --retries 10 --delay 15
```

Why the extra flags:

- `--gas-estimate-multiplier 1000`: Forge estimates gas with a local simulation that does not include Sepolia's
  current gas rules, so it underestimates contract creation (about 1.3M simulated vs about 8.4M actually used) and the
  transaction runs out of gas. 10x the estimate stays below the per-transaction gas cap.
- `--retries 10 --delay 15`: Etherscan needs a few seconds to index a new contract before it can verify it.

The script reads the broadcasting account with `vm.readCallers()`: when signing with `--account`, `msg.sender` inside
the script is Foundry's default sender, not your wallet.

The script prints `Tales42 deployed at: 0x...` and records the transaction in
`broadcast/DeployTales42.s.sol/11155111/run-latest.json`. The token is then visible at
`https://sepolia.etherscan.io/token/<address>`.

If verification fails, retry it alone, or use Sourcify:

```bash
forge verify-contract <address> Tales42 --chain sepolia --watch \
  --constructor-args $(cast abi-encode "constructor(address,uint256)" <deployer address> 1000000000000000000000000)
forge verify-contract <address> Tales42 --chain sepolia --verifier sourcify
```

## 6. Bonus: hand ownership to the multisig

See [multisig.md](multisig.md#deployment).
