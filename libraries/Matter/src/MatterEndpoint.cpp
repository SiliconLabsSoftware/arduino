/*
 * This file is part of the Silicon Labs Arduino Core
 *
 * The MIT License (MIT)
 *
 * Copyright 2025 Silicon Laboratories Inc. www.silabs.com
 *
 * Permission is hereby granted, free of charge, to any person obtaining a copy
 * of this software and associated documentation files (the "Software"), to deal
 * in the Software without restriction, including without limitation the rights
 * to use, copy, modify, merge, publish, distribute, sublicense, and/or sell
 * copies of the Software, and to permit persons to whom the Software is
 * furnished to do so, subject to the following conditions:
 *
 * The above copyright notice and this permission notice shall be included in
 * all copies or substantial portions of the Software.
 *
 * THE SOFTWARE IS PROVIDED "AS IS", WITHOUT WARRANTY OF ANY KIND, EXPRESS OR
 * IMPLIED, INCLUDING BUT NOT LIMITED TO THE WARRANTIES OF MERCHANTABILITY,
 * FITNESS FOR A PARTICULAR PURPOSE AND NONINFRINGEMENT. IN NO EVENT SHALL THE
 * AUTHORS OR COPYRIGHT HOLDERS BE LIABLE FOR ANY CLAIM, DAMAGES OR OTHER
 * LIABILITY, WHETHER IN AN ACTION OF CONTRACT, TORT OR OTHERWISE, ARISING FROM,
 * OUT OF OR IN CONNECTION WITH THE SOFTWARE OR THE USE OR OTHER DEALINGS IN
 * THE SOFTWARE.
 */

#include <sl_common.h>
#include <app/CommandHandler.h>
#include <app/data-model/Nullable.h>
#include <app-common/zap-generated/cluster-enums.h>
#include "MatterEndpoint.h"
#include "devices/DeviceDoorLock.h"
#include "devices/DeviceWindowCovering.h"
#include "devices/MatterDevice.h"

using namespace ::chip;
using namespace ::chip::Platform;
using namespace ::chip::Credentials;
using namespace ::chip::app::Clusters;
using ::chip::app::DataModel::Nullable;

using chip::Protocols::InteractionModel::Status;
using namespace chip::app::Clusters::WindowCovering;

template<typename Base, typename T>
inline bool instanceof(const T* ptr)
{
  return dynamic_cast<const Base*>(ptr) != nullptr;
}

Status emberAfExternalAttributeReadCallback(EndpointId endpoint,
                                            ClusterId clusterId,
                                            const EmberAfAttributeMetadata* attributeMetadata,
                                            uint8_t* buffer,
                                            uint16_t maxReadLength)
{
  ChipLogProgress(DeviceLayer, "emberAfExternalAttributeReadCallback");
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpoint);

  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev) {
    return Status::Failure;
  }

  CHIP_ERROR result = dev->HandleReadEmberAfAttribute(clusterId, attributeMetadata->attributeId, buffer, maxReadLength);
  if (result != CHIP_NO_ERROR) {
    return Status::Failure;
  }
  if (!dev->IsOnline()) {
    dev->SetOnline(true);
  }
  return Status::Success;
}

Status emberAfExternalAttributeWriteCallback(EndpointId endpoint,
                                             ClusterId clusterId,
                                             const EmberAfAttributeMetadata* attributeMetadata,
                                             uint8_t* buffer)
{
  ChipLogProgress(DeviceLayer, "emberAfExternalAttributeWriteCallback");
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpoint);

  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev) {
    return Status::Failure;
  }

  CHIP_ERROR result = dev->HandleWriteEmberAfAttribute(clusterId, attributeMetadata->attributeId, buffer);
  if (result != CHIP_NO_ERROR) {
    return Status::Failure;
  }
  return Status::Success;
}

bool emberAfWindowCoveringClusterUpOrOpenCallback(app::CommandHandler* commandObj,
                                                  const app::ConcreteCommandPath& commandPath,
                                                  const WindowCovering::Commands::UpOrOpen::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterUpOrOpenCallback");

  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(commandPath.mEndpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    commandObj->AddStatus(commandPath, Status::Failure);
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_WindowCovering) {
    DeviceWindowCovering* window_covering_device = static_cast<DeviceWindowCovering*>(dev);
    window_covering_device->SetRequestedLiftPosition(0u);
    commandObj->AddStatus(commandPath, Status::Success);
    return true;
  }
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterDownOrCloseCallback(app::CommandHandler* commandObj,
                                                     const app::ConcreteCommandPath& commandPath,
                                                     const WindowCovering::Commands::DownOrClose::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterDownOrCloseCallback");

  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(commandPath.mEndpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    commandObj->AddStatus(commandPath, Status::Failure);
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_WindowCovering) {
    DeviceWindowCovering* window_covering_device = static_cast<DeviceWindowCovering*>(dev);
    window_covering_device->SetRequestedLiftPosition(10000u);
    commandObj->AddStatus(commandPath, Status::Success);
    return true;
  }
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterStopMotionCallback(app::CommandHandler* commandObj,
                                                    const app::ConcreteCommandPath& commandPath,
                                                    const WindowCovering::Commands::StopMotion::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterStopMotionCallback");

  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(commandPath.mEndpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    commandObj->AddStatus(commandPath, Status::Failure);
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_WindowCovering) {
    DeviceWindowCovering* window_covering_device = static_cast<DeviceWindowCovering*>(dev);
    window_covering_device->StopMotionRequest();
    commandObj->AddStatus(commandPath, Status::Success);
    return true;
  }
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterGoToLiftValueCallback(app::CommandHandler* commandObj,
                                                       const app::ConcreteCommandPath& commandPath,
                                                       const WindowCovering::Commands::GoToLiftValue::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterGoToLiftValueCallback");
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterGoToLiftPercentageCallback(app::CommandHandler* commandObj,
                                                            const app::ConcreteCommandPath& commandPath,
                                                            const WindowCovering::Commands::GoToLiftPercentage::DecodableType& commandData)
{
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterGoToLiftPercentageCallback");
  uint16_t percent = commandData.liftPercent100thsValue;
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(commandPath.mEndpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    commandObj->AddStatus(commandPath, Status::Failure);
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_WindowCovering) {
    DeviceWindowCovering* window_covering_device = static_cast<DeviceWindowCovering*>(dev);
    window_covering_device->SetRequestedLiftPosition(percent);
    commandObj->AddStatus(commandPath, Status::Success);
    return true;
  }
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterGoToTiltValueCallback(app::CommandHandler* commandObj,
                                                       const app::ConcreteCommandPath& commandPath,
                                                       const WindowCovering::Commands::GoToTiltValue::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterGoToTiltValueCallback");
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

bool emberAfWindowCoveringClusterGoToTiltPercentageCallback(app::CommandHandler* commandObj,
                                                            const app::ConcreteCommandPath& commandPath,
                                                            const WindowCovering::Commands::GoToTiltPercentage::DecodableType& commandData)
{
  (void)commandData;
  ChipLogProgress(DeviceLayer, "emberAfWindowCoveringClusterGoToTiltPercentageCallback");
  commandObj->AddStatus(commandPath, Status::Failure);
  return false;
}

//
// @brief Cluster Attribute Changed Callback
//
// The method is implemented by default as a weak function and it takes care of updating
// the server attribute values by calling the PostAttributeChange method. If the application overrides
// this method, it needs to handle updating attributes (ideally by calling PostAttributeChange).
//
SL_WEAK void MatterWindowCoveringClusterServerAttributeChangedCallback(const app::ConcreteAttributePath& attributePath)
{
  (void)attributePath;
}

void MatterWindowCoveringPluginServerInitCallback()
{
  ;
}

// Handles a LockDoor/UnlockDoor command. The Door Lock server has already checked the PIN code against
// the users' credentials (if one was sent or is required) - this applies the new state and reports the
// operation as a remote one, with the PIN credential that authorized it, through a LockOperation event.
static bool HandleDoorLockCommand(DeviceDoorLock* door_lock_device,
                                  DeviceDoorLock::lock_state_t state,
                                  const Nullable<chip::FabricIndex>& fabricIdx,
                                  const Nullable<chip::NodeId>& nodeId,
                                  const Optional<chip::ByteSpan>& pinCode,
                                  DoorLock::OperationErrorEnum& err)
{
  Nullable<uint16_t> userIndexNullable;
  Nullable<List<const CredentialStruct> > credentials;
  CredentialStruct credential;

  if (pinCode.HasValue()) {
    uint16_t userIndex = 0;
    uint16_t credentialIndex = 0;
    if (!door_lock_device->FindPinCredential(pinCode.Value(), userIndex, credentialIndex)) {
      err = DoorLock::OperationErrorEnum::kInvalidCredential;
      return false;
    }
    if (userIndex != 0) {
      userIndexNullable.SetNonNull(userIndex);
    }
    credential.credentialType = CredentialTypeEnum::kPin;
    credential.credentialIndex = credentialIndex;
    credentials.SetNonNull(List<const CredentialStruct>(&credential, 1));
  }

  return door_lock_device->SetLockState(state, OperationSourceEnum::kRemote, userIndexNullable, credentials, fabricIdx, nodeId);
}

bool emberAfPluginDoorLockOnDoorLockCommand(chip::EndpointId endpointId,
                                            const Nullable<chip::FabricIndex>& fabricIdx,
                                            const Nullable<chip::NodeId>& nodeId,
                                            const Optional<chip::ByteSpan>& pinCode,
                                            DoorLock::OperationErrorEnum& err)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_DoorLock) {
    return HandleDoorLockCommand(static_cast<DeviceDoorLock*>(dev), DeviceDoorLock::lock_state_t::LOCKED, fabricIdx, nodeId, pinCode, err);
  }
  return false;
}

bool emberAfPluginDoorLockOnDoorUnlockCommand(chip::EndpointId endpointId,
                                              const Nullable<chip::FabricIndex>& fabricIdx,
                                              const Nullable<chip::NodeId>& nodeId,
                                              const Optional<chip::ByteSpan>& pinCode,
                                              DoorLock::OperationErrorEnum& err)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || !dev->IsReachable()) {
    return false;
  }
  if (dev->GetDeviceType() == Device::device_type_t::kDeviceType_DoorLock) {
    return HandleDoorLockCommand(static_cast<DeviceDoorLock*>(dev), DeviceDoorLock::lock_state_t::UNLOCKED, fabricIdx, nodeId, pinCode, err);
  }
  return false;
}

bool emberAfPluginDoorLockGetUser(chip::EndpointId endpointId, uint16_t userIndex, EmberAfPluginDoorLockUserInfo& user)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || (dev->GetDeviceType() != Device::device_type_t::kDeviceType_DoorLock)) {
    return false;
  }
  return static_cast<DeviceDoorLock*>(dev)->GetUser(userIndex, user);
}

bool emberAfPluginDoorLockSetUser(chip::EndpointId endpointId, uint16_t userIndex, chip::FabricIndex creator,
                                  chip::FabricIndex modifier, const chip::CharSpan& userName, uint32_t uniqueId,
                                  UserStatusEnum userStatus, UserTypeEnum usertype, CredentialRuleEnum credentialRule,
                                  const CredentialStruct* credentials, size_t totalCredentials)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || (dev->GetDeviceType() != Device::device_type_t::kDeviceType_DoorLock)) {
    return false;
  }
  return static_cast<DeviceDoorLock*>(dev)->SetUser(userIndex, creator, modifier, userName, uniqueId, userStatus,
                                                    usertype, credentialRule, credentials, totalCredentials);
}

bool emberAfPluginDoorLockGetCredential(chip::EndpointId endpointId, uint16_t credentialIndex, CredentialTypeEnum credentialType,
                                        EmberAfPluginDoorLockCredentialInfo& credential)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || (dev->GetDeviceType() != Device::device_type_t::kDeviceType_DoorLock)) {
    return false;
  }
  return static_cast<DeviceDoorLock*>(dev)->GetCredential(credentialIndex, credentialType, credential);
}

bool emberAfPluginDoorLockSetCredential(chip::EndpointId endpointId, uint16_t credentialIndex, chip::FabricIndex creator,
                                        chip::FabricIndex modifier, DlCredentialStatus credentialStatus,
                                        CredentialTypeEnum credentialType, const chip::ByteSpan& credentialData)
{
  uint16_t endpointIndex = emberAfGetDynamicIndexFromEndpoint(endpointId);
  Device* dev = GetDeviceForEndpointIndex(endpointIndex);
  if (!dev || (dev->GetDeviceType() != Device::device_type_t::kDeviceType_DoorLock)) {
    return false;
  }
  return static_cast<DeviceDoorLock*>(dev)->SetCredential(credentialIndex, creator, modifier, credentialStatus,
                                                          credentialType, credentialData);
}
