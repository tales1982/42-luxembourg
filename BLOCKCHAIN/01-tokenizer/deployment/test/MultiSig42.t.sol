// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

import {Test} from "forge-std/Test.sol";
import {Tales42} from "code/Tales42.sol";
import {MultiSig42} from "code/MultiSig42.sol";

/// @notice Tests for MultiSig42 acting as the owner of Tales42.
contract MultiSig42Test is Test {
    Tales42 token;
    MultiSig42 multisig;
    address signerA = makeAddr("signerA");
    address signerB = makeAddr("signerB");
    address signerC = makeAddr("signerC");
    address outsider = makeAddr("outsider");
    address alice = makeAddr("alice");

    function setUp() public {
        address[] memory signers = new address[](3);
        signers[0] = signerA;
        signers[1] = signerB;
        signers[2] = signerC;
        multisig = new MultiSig42(signers, 2); // 2-of-3
        token = new Tales42(address(multisig), 1_000 ether);
    }

    function _proposeMint() internal returns (uint256) {
        bytes memory data = abi.encodeCall(Tales42.mint, (alice, 42 ether));
        vm.prank(signerA);
        return multisig.submitTransaction(address(token), 0, data);
    }

    function test_MintNeedsTwoSignatures() public {
        uint256 id = _proposeMint();
        vm.prank(signerA);
        vm.expectRevert(abi.encodeWithSelector(MultiSig42.NotEnoughConfirmations.selector, 1, 2));
        multisig.executeTransaction(id);

        vm.prank(signerB);
        multisig.confirmTransaction(id);
        vm.prank(signerB);
        multisig.executeTransaction(id);
        assertEq(token.balanceOf(alice), 42 ether);
    }

    function test_RevertWhen_OutsiderActs() public {
        uint256 id = _proposeMint();
        vm.prank(outsider);
        vm.expectRevert(MultiSig42.NotSigner.selector);
        multisig.confirmTransaction(id);
    }

    function test_RevertWhen_ConfirmTwice() public {
        uint256 id = _proposeMint();
        vm.prank(signerA);
        vm.expectRevert(MultiSig42.AlreadyConfirmed.selector);
        multisig.confirmTransaction(id);
    }

    function test_RevokeConfirmation() public {
        uint256 id = _proposeMint();
        vm.prank(signerB);
        multisig.confirmTransaction(id);
        vm.prank(signerB);
        multisig.revokeConfirmation(id);
        vm.prank(signerA);
        vm.expectRevert(abi.encodeWithSelector(MultiSig42.NotEnoughConfirmations.selector, 1, 2));
        multisig.executeTransaction(id);
    }

    function test_RevertWhen_ExecuteTwice() public {
        uint256 id = _proposeMint();
        vm.prank(signerB);
        multisig.confirmTransaction(id);
        vm.prank(signerB);
        multisig.executeTransaction(id);
        vm.prank(signerC);
        vm.expectRevert(MultiSig42.AlreadyExecuted.selector);
        multisig.executeTransaction(id);
    }

    function test_RevertWhen_SignerMintsDirectly() public {
        vm.prank(signerA);
        vm.expectRevert();
        token.mint(signerA, 1 ether);
    }

    function test_RevertWhen_BadConfiguration() public {
        address[] memory signers = new address[](2);
        signers[0] = signerA;
        signers[1] = signerA; // duplicate
        vm.expectRevert(MultiSig42.InvalidConfiguration.selector);
        new MultiSig42(signers, 1);
    }
}
