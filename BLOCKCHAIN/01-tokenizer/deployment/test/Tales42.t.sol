// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

import {Test} from "forge-std/Test.sol";
import {Tales42} from "code/Tales42.sol";
import {Ownable} from "@openzeppelin/contracts/access/Ownable.sol";

/// @notice Unit tests for the Tales42 token: ERC-20 behaviour and owner privileges.
contract Tales42Test is Test {
    Tales42 token;
    address owner = makeAddr("owner");
    address alice = makeAddr("alice");
    address bob = makeAddr("bob");
    uint256 constant INITIAL_SUPPLY = 1_000_000 ether; // "ether" = 10**18, i.e. 1,000,000 TL42

    function setUp() public {
        token = new Tales42(owner, INITIAL_SUPPLY);
    }

    function test_Metadata() public view {
        assertEq(token.name(), "Tales42");
        assertEq(token.symbol(), "TL42");
        assertEq(token.decimals(), 18);
        assertEq(token.totalSupply(), INITIAL_SUPPLY);
        assertEq(token.balanceOf(owner), INITIAL_SUPPLY);
    }

    function test_Transfer() public {
        vm.prank(owner);
        token.transfer(alice, 100 ether);
        assertEq(token.balanceOf(alice), 100 ether);
    }

    function test_ApproveAndTransferFrom() public {
        vm.prank(owner);
        token.approve(alice, 50 ether);
        vm.prank(alice);
        token.transferFrom(owner, bob, 50 ether);
        assertEq(token.balanceOf(bob), 50 ether);
        assertEq(token.allowance(owner, alice), 0);
    }

    function test_OwnerCanMint() public {
        vm.prank(owner);
        token.mint(alice, 10 ether);
        assertEq(token.balanceOf(alice), 10 ether);
    }

    function test_RevertWhen_NonOwnerMints() public {
        vm.prank(alice);
        vm.expectRevert(abi.encodeWithSelector(Ownable.OwnableUnauthorizedAccount.selector, alice));
        token.mint(alice, 10 ether);
    }

    function test_RevertWhen_MintExceedsCap() public {
        // Read values before vm.prank: prank applies to the next external call, including view calls.
        uint256 maxSupply = token.MAX_SUPPLY();
        uint256 tooMuch = maxSupply - INITIAL_SUPPLY + 1;
        vm.expectRevert(abi.encodeWithSelector(Tales42.MaxSupplyExceeded.selector, maxSupply + 1, maxSupply));
        vm.prank(owner);
        token.mint(alice, tooMuch);
    }

    function test_Burn() public {
        vm.prank(owner);
        token.burn(1 ether);
        assertEq(token.totalSupply(), INITIAL_SUPPLY - 1 ether);
    }
}
