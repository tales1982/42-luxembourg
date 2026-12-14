// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

import {Script, console} from "forge-std/Script.sol";
import {Tales42} from "code/Tales42.sol";
import {MultiSig42} from "code/MultiSig42.sol";

/// @notice Deploys a 2-of-3 multisig and transfers ownership of the deployed token to it.
/// @dev Reads TOKEN_ADDRESS, SIGNER_1, SIGNER_2 and SIGNER_3 from the environment (.env).
contract DeployMultiSig42 is Script {
    function run() external returns (MultiSig42 multisig) {
        Tales42 token = Tales42(vm.envAddress("TOKEN_ADDRESS"));
        address[] memory signers = new address[](3);
        signers[0] = vm.envAddress("SIGNER_1");
        signers[1] = vm.envAddress("SIGNER_2");
        signers[2] = vm.envAddress("SIGNER_3");

        vm.startBroadcast();
        multisig = new MultiSig42(signers, 2);
        token.transferOwnership(address(multisig));
        vm.stopBroadcast();

        console.log("MultiSig42 deployed at:", address(multisig));
        console.log("Token owner is now:", token.owner());
    }
}
