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

#ifndef MATTER_DOOR_LOCK_SECURE_H
#define MATTER_DOOR_LOCK_SECURE_H

#include "MatterDoorLock.h"
#include "devices/DeviceDoorLockSecure.h"
#include <initializer_list>

class DoorLockSecureCommandHandler;

class MatterDoorLockSecure : public MatterDoorLock {
public:
  using CredentialTypeEnum = chip::app::Clusters::DoorLock::CredentialTypeEnum;
  using Feature = chip::app::Clusters::DoorLock::Feature;

  MatterDoorLockSecure();
  ~MatterDoorLockSecure();
  bool begin() override;
  void end() override;

  bool setFeatures(uint32_t feature_map);
  bool setFeatures(std::initializer_list<Feature> features);
  bool enable_pin_code();
  bool enable_rfid_credential();
  bool enable_user_database();

  bool set_credential(CredentialTypeEnum type, uint16_t index, const uint8_t* data, uint8_t len);
  bool clear_credential(CredentialTypeEnum type, uint16_t index);
  bool set_pin_code(const String& pin_code, uint16_t index = 1);
  bool set_rfid_code(const String& rfid_code, uint16_t index = 1);
  bool clear_pin_code(uint16_t index = 1);
  bool clear_rfid_code(uint16_t index = 1);

  bool report_credential_unlock(CredentialTypeEnum type, uint16_t index);
  bool report_pin_unlock(uint16_t index = 1);
  bool report_rfid_unlock(uint16_t index = 1);

  void set_require_pin_for_remote_operation(bool require_pin);
  bool get_require_pin_for_remote_operation();

  void set_credential_changed_callback(void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index));

private:
  bool enable_feature(Feature feature);
  DeviceDoorLockSecure* secure_device();

  uint32_t feature_map;
  bool features_configured;
  bool require_pin_for_remote_operation;
  void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index);
  EmberAfCluster* endpoint_clusters;
  EmberAfAttributeMetadata* door_lock_attributes;
  DoorLockSecureCommandHandler* command_handler;
};

#endif // MATTER_DOOR_LOCK_SECURE_H
