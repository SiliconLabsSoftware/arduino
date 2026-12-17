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

#pragma once

#include "DeviceDoorLock.h"

class DeviceDoorLockSecure : public DeviceDoorLock
{
public:
  using Feature = chip::app::Clusters::DoorLock::Feature;

  // Credential/user storage capacity - fixed-size, no dynamic allocation
  static const uint16_t kMaxUsers = 10u;
  static const uint16_t kMaxPinCredentials = 10u;
  static const uint16_t kMaxRfidCredentials = 10u;
  static const uint8_t kMaxCredentialsPerUser = 2u;
  static const uint8_t kMaxCredentialDataLength = 20u;
  static const uint8_t kMaxUserNameLength = 10u;

  static const uint8_t kMinPinCodeLength = 4u;
  static const uint8_t kMaxPinCodeLength = 8u;
  static const uint8_t kMinRfidCodeLength = 4u;
  static const uint8_t kMaxRfidCodeLength = kMaxCredentialDataLength;

  DeviceDoorLockSecure(const char* device_name, uint32_t feature_map);

  bool HasFeature(Feature feature) const;
  uint32_t GetDoorLockClusterFeatureMap() override;

  bool GetRequirePinForRemoteOperation();
  void SetRequirePinForRemoteOperation(bool require_pin);

  bool FindPinCredential(const chip::ByteSpan& pin, uint16_t& out_user_index, uint16_t& out_credential_index) override;
  bool GetUser(uint16_t user_index, EmberAfPluginDoorLockUserInfo& user) override;
  bool SetUser(uint16_t user_index, chip::FabricIndex creator, chip::FabricIndex modifier,
               const chip::CharSpan& user_name, uint32_t unique_id, UserStatusEnum user_status,
               UserTypeEnum user_type, CredentialRuleEnum credential_rule,
               const CredentialStructType* credentials, size_t total_credentials) override;
  bool GetCredential(uint16_t credential_index, CredentialTypeEnum credential_type,
                     EmberAfPluginDoorLockCredentialInfo& credential) override;
  bool SetCredential(uint16_t credential_index, chip::FabricIndex creator, chip::FabricIndex modifier,
                     DlCredentialStatus credential_status, CredentialTypeEnum credential_type,
                     const chip::ByteSpan& credential_data) override;

  bool SetLocalCredential(CredentialTypeEnum type, uint16_t index, const uint8_t* data, uint8_t len);
  bool ClearLocalCredential(CredentialTypeEnum type, uint16_t index);
  bool ReportCredentialUnlock(CredentialTypeEnum type, uint16_t index);
  void SetCredentialChangedCallback(void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index));

  CHIP_ERROR HandleReadEmberAfAttribute(ClusterId clusterId,
                                        chip::AttributeId attributeId,
                                        uint8_t* buffer,
                                        uint16_t maxReadLength) override;

  CHIP_ERROR HandleWriteEmberAfAttribute(ClusterId clusterId,
                                         chip::AttributeId attributeId,
                                         uint8_t* buffer) override;

private:
  struct CredentialSlot {
    bool occupied = false;
    uint8_t data[kMaxCredentialDataLength] = { 0 };
    uint8_t data_length = 0;
    chip::FabricIndex created_by = chip::kUndefinedFabricIndex;
    chip::FabricIndex last_modified_by = chip::kUndefinedFabricIndex;
  };

  struct UserSlot {
    bool occupied = false;
    char name[kMaxUserNameLength + 1] = { 0 };
    uint8_t name_length = 0;
    uint32_t unique_id = 0xFFFFFFFF;
    UserStatusEnum status = UserStatusEnum::kAvailable;
    UserTypeEnum type = UserTypeEnum::kUnrestrictedUser;
    CredentialRuleEnum credential_rule = CredentialRuleEnum::kSingle;
    CredentialStructType credentials[kMaxCredentialsPerUser];
    uint8_t total_credentials = 0;
    chip::FabricIndex created_by = chip::kUndefinedFabricIndex;
    chip::FabricIndex last_modified_by = chip::kUndefinedFabricIndex;
  };

  CredentialSlot* GetCredentialSlot(CredentialTypeEnum type, uint16_t index);
  uint16_t FindUserForCredential(CredentialTypeEnum type, uint16_t credential_index);
  bool AttachLocalCredentialToUser(CredentialTypeEnum type, uint16_t credential_index);
  void DetachCredentialFromUsers(CredentialTypeEnum type, uint16_t credential_index);
  void NotifyCredentialChanged(CredentialTypeEnum type, uint16_t index);
  void HandleRequirePinStatusChanged();

  CredentialSlot pin_credentials[kMaxPinCredentials];
  CredentialSlot rfid_credentials[kMaxRfidCredentials];
  UserSlot users[kMaxUsers];

  void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index);

  uint32_t door_lock_cluster_feature_map;
  bool require_pin_for_remote_operation;

  static const uint8_t credential_rules_support = 0x01u; // 'Single' credential rule only
};
