/*
 * This file is part of the Silicon Labs Arduino Core
 *
 * The MIT License (MIT)
 *
 * Copyright 2026 Silicon Laboratories Inc. www.silabs.com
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

#include "DeviceDoorLockSecure.h"

using chip::app::DataModel::List;
using chip::app::DataModel::Nullable;

DeviceDoorLockSecure::DeviceDoorLockSecure(const char* device_name, uint32_t feature_map) :
  DeviceDoorLock(device_name),
  credential_changed_cb(nullptr),
  door_lock_cluster_feature_map(feature_map),
  require_pin_for_remote_operation(false)
{
  ;
}

bool DeviceDoorLockSecure::HasFeature(Feature feature) const
{
  return (this->door_lock_cluster_feature_map & static_cast<uint32_t>(feature)) != 0;
}

uint32_t DeviceDoorLockSecure::GetDoorLockClusterFeatureMap()
{
  return this->door_lock_cluster_feature_map;
}

bool DeviceDoorLockSecure::GetRequirePinForRemoteOperation()
{
  return this->require_pin_for_remote_operation;
}

void DeviceDoorLockSecure::SetRequirePinForRemoteOperation(bool require_pin)
{
  bool changed = this->require_pin_for_remote_operation != require_pin;
  this->require_pin_for_remote_operation = require_pin;
  if (changed) {
    this->HandleRequirePinStatusChanged();
    CallDeviceChangeCallback();
  }
}

DeviceDoorLockSecure::CredentialSlot* DeviceDoorLockSecure::GetCredentialSlot(CredentialTypeEnum type, uint16_t index)
{
  if (index == 0) {
    return nullptr; // The programming PIN (index 0) is not supported
  }
  if ((type == CredentialTypeEnum::kPin) && this->HasFeature(Feature::kPinCredential)) {
    return (index <= kMaxPinCredentials) ? &this->pin_credentials[index - 1] : nullptr;
  }
  if ((type == CredentialTypeEnum::kRfid) && this->HasFeature(Feature::kRfidCredential)) {
    return (index <= kMaxRfidCredentials) ? &this->rfid_credentials[index - 1] : nullptr;
  }
  return nullptr;
}

uint16_t DeviceDoorLockSecure::FindUserForCredential(CredentialTypeEnum type, uint16_t credential_index)
{
  for (uint16_t i = 0; i < kMaxUsers; i++) {
    UserSlot& slot = this->users[i];
    if (!slot.occupied) {
      continue;
    }
    for (uint8_t c = 0; c < slot.total_credentials; c++) {
      if ((slot.credentials[c].credentialType == type) && (slot.credentials[c].credentialIndex == credential_index)) {
        return i + 1;
      }
    }
  }
  return 0;
}

bool DeviceDoorLockSecure::AttachLocalCredentialToUser(CredentialTypeEnum type, uint16_t credential_index)
{
  // The Door Lock server only accepts credentials that belong to a user, so a credential provisioned
  // from the sketch gets its own user (named e.g. "PIN 1" or "RFID 1")
  for (uint16_t i = 0; i < kMaxUsers; i++) {
    UserSlot& slot = this->users[i];
    if (slot.occupied) {
      continue;
    }
    slot = UserSlot();
    slot.occupied = true;
    int name_length = snprintf(slot.name, sizeof(slot.name), "%s %u",
                               (type == CredentialTypeEnum::kPin) ? "PIN" : "RFID", credential_index);
    slot.name_length = (name_length < 0) ? 0 : static_cast<uint8_t>(strnlen(slot.name, sizeof(slot.name)));
    slot.status = UserStatusEnum::kOccupiedEnabled;
    slot.credentials[0].credentialType = type;
    slot.credentials[0].credentialIndex = credential_index;
    slot.total_credentials = 1;
    return true;
  }
  return false;
}

void DeviceDoorLockSecure::DetachCredentialFromUsers(CredentialTypeEnum type, uint16_t credential_index)
{
  for (uint16_t i = 0; i < kMaxUsers; i++) {
    UserSlot& slot = this->users[i];
    if (!slot.occupied) {
      continue;
    }
    uint8_t kept = 0;
    for (uint8_t c = 0; c < slot.total_credentials; c++) {
      if ((slot.credentials[c].credentialType == type) && (slot.credentials[c].credentialIndex == credential_index)) {
        continue;
      }
      slot.credentials[kept++] = slot.credentials[c];
    }
    bool detached = kept != slot.total_credentials;
    slot.total_credentials = kept;
    // Same as when a controller clears a user's last credential: the user is removed too
    if (detached && (kept == 0)) {
      slot = UserSlot();
    }
  }
}

void DeviceDoorLockSecure::NotifyCredentialChanged(CredentialTypeEnum type, uint16_t index)
{
  if (this->credential_changed_cb) {
    this->credential_changed_cb(type, index);
  }
  CallDeviceChangeCallback();
}

bool DeviceDoorLockSecure::FindPinCredential(const chip::ByteSpan& pin, uint16_t& out_user_index, uint16_t& out_credential_index)
{
  if (!this->HasFeature(Feature::kPinCredential)) {
    return false;
  }
  for (uint16_t i = 0; i < kMaxPinCredentials; i++) {
    CredentialSlot& slot = this->pin_credentials[i];
    if (slot.occupied && (slot.data_length == pin.size()) && (memcmp(slot.data, pin.data(), pin.size()) == 0)) {
      out_credential_index = i + 1;
      out_user_index = this->FindUserForCredential(CredentialTypeEnum::kPin, out_credential_index);
      return true;
    }
  }
  return false;
}

bool DeviceDoorLockSecure::GetUser(uint16_t user_index, EmberAfPluginDoorLockUserInfo& user)
{
  if (!this->HasFeature(Feature::kUser) || (user_index == 0) || (user_index > kMaxUsers)) {
    return false;
  }
  UserSlot& slot = this->users[user_index - 1];

  if (!slot.occupied) {
    user.userStatus = UserStatusEnum::kAvailable;
    user.credentials = chip::Span<const CredentialStructType>();
    return true;
  }

  user.userName = chip::CharSpan(slot.name, slot.name_length);
  user.credentials = chip::Span<const CredentialStructType>(slot.credentials, slot.total_credentials);
  user.userUniqueId = slot.unique_id;
  user.userStatus = slot.status;
  user.userType = slot.type;
  user.credentialRule = slot.credential_rule;
  user.creationSource = (slot.created_by != chip::kUndefinedFabricIndex) ? DlAssetSource::kMatterIM : DlAssetSource::kUnspecified;
  user.createdBy = slot.created_by;
  user.modificationSource = (slot.last_modified_by != chip::kUndefinedFabricIndex) ? DlAssetSource::kMatterIM : DlAssetSource::kUnspecified;
  user.lastModifiedBy = slot.last_modified_by;
  return true;
}

bool DeviceDoorLockSecure::SetUser(uint16_t user_index, chip::FabricIndex creator, chip::FabricIndex modifier,
                                   const chip::CharSpan& user_name, uint32_t unique_id, UserStatusEnum user_status,
                                   UserTypeEnum user_type, CredentialRuleEnum credential_rule,
                                   const CredentialStructType* credentials, size_t total_credentials)
{
  if (!this->HasFeature(Feature::kUser) || (user_index == 0) || (user_index > kMaxUsers)) {
    return false;
  }
  UserSlot& slot = this->users[user_index - 1];

  if (user_status == UserStatusEnum::kAvailable) {
    slot = UserSlot();
    CallDeviceChangeCallback();
    return true;
  }

  if ((credentials == nullptr && total_credentials > 0) || (total_credentials > kMaxCredentialsPerUser)) {
    return false;
  }

  slot.occupied = true;
  size_t name_length = user_name.size();
  if (name_length > kMaxUserNameLength) {
    name_length = kMaxUserNameLength;
  }
  memcpy(slot.name, user_name.data(), name_length);
  slot.name[name_length] = '\0';
  slot.name_length = static_cast<uint8_t>(name_length);
  slot.unique_id = unique_id;
  slot.status = user_status;
  slot.type = user_type;
  slot.credential_rule = credential_rule;
  for (size_t i = 0; i < total_credentials; i++) {
    slot.credentials[i] = credentials[i];
  }
  slot.total_credentials = static_cast<uint8_t>(total_credentials);
  slot.created_by = creator;
  slot.last_modified_by = modifier;

  CallDeviceChangeCallback();
  return true;
}

bool DeviceDoorLockSecure::GetCredential(uint16_t credential_index, CredentialTypeEnum credential_type,
                                         EmberAfPluginDoorLockCredentialInfo& credential)
{
  CredentialSlot* slot = this->GetCredentialSlot(credential_type, credential_index);
  if (slot == nullptr) {
    return false;
  }

  credential.credentialType = credential_type;
  if (!slot->occupied) {
    credential.status = DlCredentialStatus::kAvailable;
    return true;
  }

  credential.status = DlCredentialStatus::kOccupied;
  credential.credentialData = chip::ByteSpan(slot->data, slot->data_length);
  credential.creationSource = (slot->created_by != chip::kUndefinedFabricIndex) ? DlAssetSource::kMatterIM : DlAssetSource::kUnspecified;
  credential.createdBy = slot->created_by;
  credential.modificationSource = (slot->last_modified_by != chip::kUndefinedFabricIndex) ? DlAssetSource::kMatterIM : DlAssetSource::kUnspecified;
  credential.lastModifiedBy = slot->last_modified_by;
  return true;
}

bool DeviceDoorLockSecure::SetCredential(uint16_t credential_index, chip::FabricIndex creator, chip::FabricIndex modifier,
                                         DlCredentialStatus credential_status, CredentialTypeEnum credential_type,
                                         const chip::ByteSpan& credential_data)
{
  // Called by the Door Lock server - it keeps the users' credential lists in sync itself
  CredentialSlot* slot = this->GetCredentialSlot(credential_type, credential_index);
  if (slot == nullptr) {
    return false;
  }

  if (credential_status == DlCredentialStatus::kAvailable) {
    *slot = CredentialSlot();
  } else {
    if (credential_data.size() > kMaxCredentialDataLength) {
      return false;
    }
    slot->occupied = true;
    memcpy(slot->data, credential_data.data(), credential_data.size());
    slot->data_length = static_cast<uint8_t>(credential_data.size());
    slot->created_by = creator;
    slot->last_modified_by = modifier;
  }

  this->NotifyCredentialChanged(credential_type, credential_index);
  return true;
}

bool DeviceDoorLockSecure::SetLocalCredential(CredentialTypeEnum type, uint16_t index, const uint8_t* data, uint8_t len)
{
  CredentialSlot* slot = this->GetCredentialSlot(type, index);
  if ((slot == nullptr) || (data == nullptr)) {
    return false;
  }

  uint8_t min_length = (type == CredentialTypeEnum::kPin) ? kMinPinCodeLength : kMinRfidCodeLength;
  uint8_t max_length = (type == CredentialTypeEnum::kPin) ? kMaxPinCodeLength : kMaxRfidCodeLength;
  if ((len < min_length) || (len > max_length)) {
    return false;
  }

  // Reject a credential that's already stored at another index - the Door Lock server does the same
  CredentialSlot* slots = (type == CredentialTypeEnum::kPin) ? this->pin_credentials : this->rfid_credentials;
  uint16_t slot_count = (type == CredentialTypeEnum::kPin) ? kMaxPinCredentials : kMaxRfidCredentials;
  for (uint16_t i = 0; i < slot_count; i++) {
    if ((&slots[i] != slot) && slots[i].occupied && (slots[i].data_length == len) && (memcmp(slots[i].data, data, len) == 0)) {
      return false;
    }
  }

  if (this->HasFeature(Feature::kUser) && (this->FindUserForCredential(type, index) == 0)) {
    if (!this->AttachLocalCredentialToUser(type, index)) {
      return false; // No free user left
    }
  }

  slot->occupied = true;
  memcpy(slot->data, data, len);
  slot->data_length = len;
  slot->created_by = chip::kUndefinedFabricIndex;
  slot->last_modified_by = chip::kUndefinedFabricIndex;

  this->NotifyCredentialChanged(type, index);
  return true;
}

bool DeviceDoorLockSecure::ClearLocalCredential(CredentialTypeEnum type, uint16_t index)
{
  CredentialSlot* slot = this->GetCredentialSlot(type, index);
  if (slot == nullptr) {
    return false;
  }
  if (!slot->occupied) {
    return true;
  }

  *slot = CredentialSlot();
  this->DetachCredentialFromUsers(type, index);
  this->NotifyCredentialChanged(type, index);
  return true;
}

bool DeviceDoorLockSecure::ReportCredentialUnlock(CredentialTypeEnum type, uint16_t index)
{
  CredentialSlot* slot = this->GetCredentialSlot(type, index);
  if ((slot == nullptr) || !slot->occupied) {
    return false;
  }

  uint16_t found_user_index = this->FindUserForCredential(type, index);
  if ((found_user_index != 0) && (this->users[found_user_index - 1].status == UserStatusEnum::kOccupiedDisabled)) {
    return false;
  }
  Nullable<uint16_t> user_index;
  if (found_user_index != 0) {
    user_index.SetNonNull(found_user_index);
  }

  CredentialStructType credential;
  credential.credentialType = type;
  credential.credentialIndex = index;
  List<const CredentialStructType> credential_list(&credential, 1);

  OperationSourceEnum op_source = (type == CredentialTypeEnum::kPin) ? OperationSourceEnum::kKeypad : OperationSourceEnum::kRfid;
  return this->SetLockState(lock_state_t::UNLOCKED, op_source, user_index, Nullable<List<const CredentialStructType> >(credential_list));
}

void DeviceDoorLockSecure::SetCredentialChangedCallback(void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index))
{
  this->credential_changed_cb = credential_changed_cb;
}

CHIP_ERROR DeviceDoorLockSecure::HandleReadEmberAfAttribute(ClusterId clusterId,
                                                            chip::AttributeId attributeId,
                                                            uint8_t* buffer,
                                                            uint16_t maxReadLength)
{
  using namespace ::chip::app::Clusters::DoorLock::Attributes;

  if (!this->reachable || (clusterId != chip::app::Clusters::DoorLock::Id)) {
    return DeviceDoorLock::HandleReadEmberAfAttribute(clusterId, attributeId, buffer, maxReadLength);
  }

  if ((attributeId == NumberOfTotalUsersSupported::Id) && (maxReadLength == 2)) {
    uint16_t value = kMaxUsers;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == NumberOfPINUsersSupported::Id) && (maxReadLength == 2)) {
    uint16_t value = kMaxPinCredentials;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == NumberOfRFIDUsersSupported::Id) && (maxReadLength == 2)) {
    uint16_t value = kMaxRfidCredentials;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == NumberOfCredentialsSupportedPerUser::Id) && (maxReadLength == 1)) {
    uint8_t value = kMaxCredentialsPerUser;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == MaxPINCodeLength::Id) && (maxReadLength == 1)) {
    uint8_t value = kMaxPinCodeLength;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == MinPINCodeLength::Id) && (maxReadLength == 1)) {
    uint8_t value = kMinPinCodeLength;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == MaxRFIDCodeLength::Id) && (maxReadLength == 1)) {
    uint8_t value = kMaxRfidCodeLength;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == MinRFIDCodeLength::Id) && (maxReadLength == 1)) {
    uint8_t value = kMinRfidCodeLength;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == CredentialRulesSupport::Id) && (maxReadLength == 1)) {
    uint8_t value = this->credential_rules_support;
    memcpy(buffer, &value, sizeof(value));
  } else if ((attributeId == RequirePINforRemoteOperation::Id) && (maxReadLength == 1)) {
    uint8_t value = this->require_pin_for_remote_operation ? 1u : 0u;
    memcpy(buffer, &value, sizeof(value));
  } else {
    return DeviceDoorLock::HandleReadEmberAfAttribute(clusterId, attributeId, buffer, maxReadLength);
  }

  return CHIP_NO_ERROR;
}

CHIP_ERROR DeviceDoorLockSecure::HandleWriteEmberAfAttribute(ClusterId clusterId,
                                                             chip::AttributeId attributeId,
                                                             uint8_t* buffer)
{
  using namespace ::chip::app::Clusters::DoorLock::Attributes;

  if (this->reachable && (clusterId == chip::app::Clusters::DoorLock::Id) && (attributeId == RequirePINforRemoteOperation::Id)) {
    this->SetRequirePinForRemoteOperation(*buffer != 0);
    return CHIP_NO_ERROR;
  }
  return DeviceDoorLock::HandleWriteEmberAfAttribute(clusterId, attributeId, buffer);
}

void DeviceDoorLockSecure::HandleRequirePinStatusChanged()
{
  using namespace ::chip::app::Clusters;
  ScheduleMatterReportingCallback(this->endpoint_id, DoorLock::Id, DoorLock::Attributes::RequirePINforRemoteOperation::Id);
}
