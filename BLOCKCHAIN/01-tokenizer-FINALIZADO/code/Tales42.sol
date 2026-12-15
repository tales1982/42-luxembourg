// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

import {ERC20} from "@openzeppelin/contracts/token/ERC20/ERC20.sol";
import {ERC20Burnable} from "@openzeppelin/contracts/token/ERC20/extensions/ERC20Burnable.sol";
import {Ownable} from "@openzeppelin/contracts/access/Ownable.sol";

/// @title Tales42 (TL42)
/// @notice ERC-20 token for the 42 Tokenizer project.
/// @dev Only the owner can mint new tokens, and never above MAX_SUPPLY.
contract Tales42 is ERC20, ERC20Burnable, Ownable {
    /// @notice Maximum amount of tokens that can ever exist (18 decimals).
    uint256 public constant MAX_SUPPLY = 42_000_000 * 10 ** 18;

    /// @notice Thrown when a mint would push the total supply above MAX_SUPPLY.
    error MaxSupplyExceeded(uint256 requestedSupply, uint256 maxSupply);

    /// @param initialOwner Account that receives contract ownership and the initial supply.
    /// @param initialSupply Amount minted at deployment (in smallest units).
    constructor(address initialOwner, uint256 initialSupply) ERC20("Tales42", "TL42") Ownable(initialOwner) {
        _mintWithinCap(initialOwner, initialSupply);
    }

    /// @notice Mints new tokens to `recipient`. Owner only.
    function mint(address recipient, uint256 amount) external onlyOwner {
        _mintWithinCap(recipient, amount);
    }

    /// @dev Mints after checking the supply cap.
    function _mintWithinCap(address recipient, uint256 amount) private {
        uint256 newSupply = totalSupply() + amount;
        if (newSupply > MAX_SUPPLY) revert MaxSupplyExceeded(newSupply, MAX_SUPPLY);
        _mint(recipient, amount);
    }
}
