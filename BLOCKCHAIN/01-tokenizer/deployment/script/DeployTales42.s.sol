// SPDX-License-Identifier: MIT
pragma solidity ^0.8.24;

import {Script, console} from "forge-std/Script.sol";
import {Tales42} from "code/Tales42.sol";

/// @notice Deploys Tales42 and mints 1,000,000 TL42 to the deployer, who becomes the owner.
contract DeployTales42 is Script {
    function run() external returns (Tales42 token) {
        vm.startBroadcast(); // every call until stopBroadcast is sent as a real transaction
        // msg.sender is Foundry's default sender when signing with --account, so ask for the real broadcaster.
        (, address deployer,) = vm.readCallers();
        token = new Tales42(deployer, 1_000_000 ether);
        vm.stopBroadcast();
        console.log("Tales42 deployed at:", address(token));
    }
}
