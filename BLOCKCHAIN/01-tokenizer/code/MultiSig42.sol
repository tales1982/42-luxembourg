// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

/// @title MultiSig42
/// @notice M-of-N multisig wallet: a transaction is executed only after
///         `requiredConfirmations` different signers have confirmed it.
/// @dev Used as the owner of the Tales42 token, so minting and ownership changes require several signatures.
contract MultiSig42 {
    struct Transaction {
        address target; // contract or account to call
        uint256 value; // native coin (ETH) sent along, in wei
        bytes data; // ABI-encoded call, e.g. mint(to, amount)
        bool executed; // true once executed
        uint256 confirmationCount;
    }

    address[] public signers;
    mapping(address => bool) public isSigner;
    uint256 public immutable requiredConfirmations;

    Transaction[] public transactions;
    /// @dev transactionId => signer => has confirmed?
    mapping(uint256 => mapping(address => bool)) public hasConfirmed;

    event TransactionSubmitted(
        uint256 indexed transactionId, address indexed signer, address target, uint256 value, bytes data
    );
    event TransactionConfirmed(uint256 indexed transactionId, address indexed signer);
    event ConfirmationRevoked(uint256 indexed transactionId, address indexed signer);
    event TransactionExecuted(uint256 indexed transactionId, address indexed signer);

    error NotSigner();
    error InvalidConfiguration();
    error TransactionNotFound();
    error AlreadyExecuted();
    error AlreadyConfirmed();
    error NotConfirmed();
    error NotEnoughConfirmations(uint256 current, uint256 required);
    error ExecutionFailed(bytes returnData);

    modifier onlySigner() {
        if (!isSigner[msg.sender]) revert NotSigner();
        _;
    }

    modifier pending(uint256 transactionId) {
        if (transactionId >= transactions.length) revert TransactionNotFound();
        if (transactions[transactionId].executed) revert AlreadyExecuted();
        _;
    }

    /// @param initialSigners Addresses allowed to sign (no duplicates, no address(0)).
    /// @param confirmationsNeeded Number of confirmations required (1..signers.length).
    constructor(address[] memory initialSigners, uint256 confirmationsNeeded) {
        if (confirmationsNeeded == 0 || confirmationsNeeded > initialSigners.length) revert InvalidConfiguration();
        for (uint256 i = 0; i < initialSigners.length; i++) {
            address signer = initialSigners[i];
            if (signer == address(0) || isSigner[signer]) revert InvalidConfiguration();
            isSigner[signer] = true;
            signers.push(signer);
        }
        requiredConfirmations = confirmationsNeeded;
    }

    /// @notice Proposes a transaction and counts the proposer's confirmation.
    function submitTransaction(address target, uint256 value, bytes calldata data)
        external
        onlySigner
        returns (uint256 transactionId)
    {
        transactionId = transactions.length;
        transactions.push(Transaction(target, value, data, false, 0));
        emit TransactionSubmitted(transactionId, msg.sender, target, value, data);
        confirmTransaction(transactionId);
    }

    /// @notice Confirms (signs) a pending transaction.
    function confirmTransaction(uint256 transactionId) public onlySigner pending(transactionId) {
        if (hasConfirmed[transactionId][msg.sender]) revert AlreadyConfirmed();
        hasConfirmed[transactionId][msg.sender] = true;
        transactions[transactionId].confirmationCount++;
        emit TransactionConfirmed(transactionId, msg.sender);
    }

    /// @notice Withdraws the caller's confirmation from a transaction not yet executed.
    function revokeConfirmation(uint256 transactionId) external onlySigner pending(transactionId) {
        if (!hasConfirmed[transactionId][msg.sender]) revert NotConfirmed();
        hasConfirmed[transactionId][msg.sender] = false;
        transactions[transactionId].confirmationCount--;
        emit ConfirmationRevoked(transactionId, msg.sender);
    }

    /// @notice Executes the transaction once enough confirmations have been collected.
    function executeTransaction(uint256 transactionId) external onlySigner pending(transactionId) {
        Transaction storage transaction = transactions[transactionId];
        if (transaction.confirmationCount < requiredConfirmations) {
            revert NotEnoughConfirmations(transaction.confirmationCount, requiredConfirmations);
        }
        // Mark as executed before the external call to prevent reentrancy and double execution.
        transaction.executed = true;
        (bool success, bytes memory returnData) = transaction.target.call{value: transaction.value}(transaction.data);
        if (!success) revert ExecutionFailed(returnData);
        emit TransactionExecuted(transactionId, msg.sender);
    }

    function getSigners() external view returns (address[] memory) {
        return signers;
    }

    function getTransactionCount() external view returns (uint256) {
        return transactions.length;
    }

    /// @notice Lets the multisig receive native coin (ETH).
    receive() external payable {}
}
