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

#include "MatterDoorLockSecure.h"
#include <app/CommandHandlerInterface.h>
#include <app/CommandHandlerInterfaceRegistry.h>

using namespace ::chip;
using namespace ::chip::app::Clusters;

// The Door Lock server implements these commands, but the precompiled command dispatcher only routes
// LockDoor/UnlockDoor - DoorLockSecureCommandHandler forwards the user/credential commands to them
bool emberAfDoorLockClusterSetUserCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                           const DoorLock::Commands::SetUser::DecodableType& commandData);
bool emberAfDoorLockClusterGetUserCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                           const DoorLock::Commands::GetUser::DecodableType& commandData);
bool emberAfDoorLockClusterClearUserCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                             const DoorLock::Commands::ClearUser::DecodableType& commandData);
bool emberAfDoorLockClusterSetCredentialCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                                 const DoorLock::Commands::SetCredential::DecodableType& commandData);
bool emberAfDoorLockClusterGetCredentialStatusCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                                       const DoorLock::Commands::GetCredentialStatus::DecodableType& commandData);
bool emberAfDoorLockClusterClearCredentialCallback(app::CommandHandler* commandObj, const app::ConcreteCommandPath& commandPath,
                                                   const DoorLock::Commands::ClearCredential::DecodableType& commandData);

class DoorLockSecureCommandHandler : public app::CommandHandlerInterface {
public:
  explicit DoorLockSecureCommandHandler(EndpointId endpoint) :
    app::CommandHandlerInterface(MakeOptional(endpoint), DoorLock::Id)
  {
    ;
  }

  void InvokeCommand(HandlerContext& handlerContext) override
  {
    // LockDoor/UnlockDoor are not handled here - they go through the regular dispatcher
    this->Forward<DoorLock::Commands::SetUser::DecodableType>(handlerContext, emberAfDoorLockClusterSetUserCallback);
    this->Forward<DoorLock::Commands::GetUser::DecodableType>(handlerContext, emberAfDoorLockClusterGetUserCallback);
    this->Forward<DoorLock::Commands::ClearUser::DecodableType>(handlerContext, emberAfDoorLockClusterClearUserCallback);
    this->Forward<DoorLock::Commands::SetCredential::DecodableType>(handlerContext, emberAfDoorLockClusterSetCredentialCallback);
    this->Forward<DoorLock::Commands::GetCredentialStatus::DecodableType>(handlerContext, emberAfDoorLockClusterGetCredentialStatusCallback);
    this->Forward<DoorLock::Commands::ClearCredential::DecodableType>(handlerContext, emberAfDoorLockClusterClearCredentialCallback);
  }

private:
  template <typename RequestT>
  void Forward(HandlerContext& handlerContext,
               bool (*callback)(app::CommandHandler*, const app::ConcreteCommandPath&, const RequestT&))
  {
    HandleCommand<RequestT>(handlerContext, [callback](HandlerContext& ctx, const RequestT& req) {
      (void)callback(&ctx.mCommandHandler, ctx.mRequestPath, req);
    });
  }
};

static const uint32_t doorLockSecureSupportedFeatures =
  static_cast<uint32_t>(DoorLock::Feature::kPinCredential)
  | static_cast<uint32_t>(DoorLock::Feature::kRfidCredential)
  | static_cast<uint32_t>(DoorLock::Feature::kUser);

static constexpr CommandId doorLockSecureIncomingCommands[] = {
  DoorLock::Commands::LockDoor::Id,
  DoorLock::Commands::UnlockDoor::Id,
  kInvalidCommandId,
};

static constexpr CommandId doorLockSecureUserIncomingCommands[] = {
  DoorLock::Commands::LockDoor::Id,
  DoorLock::Commands::UnlockDoor::Id,
  DoorLock::Commands::SetUser::Id,
  DoorLock::Commands::GetUser::Id,
  DoorLock::Commands::ClearUser::Id,
  DoorLock::Commands::SetCredential::Id,
  DoorLock::Commands::GetCredentialStatus::Id,
  DoorLock::Commands::ClearCredential::Id,
  kInvalidCommandId,
};

static constexpr CommandId doorLockSecureUserGeneratedCommands[] = {
  DoorLock::Commands::GetUserResponse::Id,
  DoorLock::Commands::SetCredentialResponse::Id,
  DoorLock::Commands::GetCredentialStatusResponse::Id,
  kInvalidCommandId,
};

// Every attribute the secure door lock can have - begin() only keeps the ones the selected features require
static DECLARE_DYNAMIC_ATTRIBUTE_LIST_BEGIN(doorLockSecureAttrs)
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::LockState::Id, INT8U, 1, ATTRIBUTE_MASK_NULLABLE),                // LockState
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::LockType::Id, INT8U, 1, 0),                                       // LockType
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::ActuatorEnabled::Id, BOOLEAN, 1, 0),                              // ActuatorEnabled
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::NumberOfTotalUsersSupported::Id, INT16U, 2, 0),                   // NumberOfTotalUsersSupported
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::NumberOfPINUsersSupported::Id, INT16U, 2, 0),                     // NumberOfPINUsersSupported
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::NumberOfRFIDUsersSupported::Id, INT16U, 2, 0),                    // NumberOfRFIDUsersSupported
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::MaxPINCodeLength::Id, INT8U, 1, 0),                               // MaxPINCodeLength
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::MinPINCodeLength::Id, INT8U, 1, 0),                               // MinPINCodeLength
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::MaxRFIDCodeLength::Id, INT8U, 1, 0),                              // MaxRFIDCodeLength
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::MinRFIDCodeLength::Id, INT8U, 1, 0),                              // MinRFIDCodeLength
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::CredentialRulesSupport::Id, BITMAP8, 1, 0),                       // CredentialRulesSupport
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::NumberOfCredentialsSupportedPerUser::Id, INT8U, 1, 0),            // NumberOfCredentialsSupportedPerUser
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::OperatingMode::Id, INT8U, 1, 0),                                  // OperatingMode
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::SupportedOperatingModes::Id, INT16U, 2, 0),                       // SupportedOperatingModes
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::RequirePINforRemoteOperation::Id, BOOLEAN, 1, ATTRIBUTE_MASK_WRITABLE), // RequirePINforRemoteOperation
DECLARE_DYNAMIC_ATTRIBUTE(DoorLock::Attributes::FeatureMap::Id, BITMAP32, 4, 0),                                  // FeatureMap
DECLARE_DYNAMIC_ATTRIBUTE_LIST_END();                                                                             // ClusterRevision auto added by LIST_END

// Door lock endpoint cluster list - begin() makes a copy with the filtered attribute and command lists
static DECLARE_DYNAMIC_CLUSTER_LIST_BEGIN(doorLockSecureEndpointClusters)
DECLARE_DYNAMIC_CLUSTER(DoorLock::Id, doorLockSecureAttrs, ZAP_CLUSTER_MASK(SERVER), doorLockSecureUserIncomingCommands, doorLockSecureUserGeneratedCommands),
DECLARE_DYNAMIC_CLUSTER(Descriptor::Id, descriptorAttrs, ZAP_CLUSTER_MASK(SERVER), nullptr, nullptr),
DECLARE_DYNAMIC_CLUSTER(BridgedDeviceBasicInformation::Id, bridgedDeviceBasicAttrs, ZAP_CLUSTER_MASK(SERVER), nullptr, nullptr)
DECLARE_DYNAMIC_CLUSTER_LIST_END;

/***************************************************************************//**
 * Tells whether a Door Lock attribute is present with the given features,
 * according to the attribute conformance of the Door Lock cluster
 *
 * @param[in] attribute_id the attribute to check
 * @param[in] feature_map the Door Lock cluster feature map
 *
 * @return true if the attribute has to be present, false otherwise
 ******************************************************************************/
static bool is_door_lock_attribute_present(AttributeId attribute_id, uint32_t feature_map)
{
  using namespace DoorLock::Attributes;
  bool has_user = (feature_map & static_cast<uint32_t>(DoorLock::Feature::kUser)) != 0;
  bool has_pin = (feature_map & static_cast<uint32_t>(DoorLock::Feature::kPinCredential)) != 0;
  bool has_rfid = (feature_map & static_cast<uint32_t>(DoorLock::Feature::kRfidCredential)) != 0;
  bool has_cota = (feature_map & static_cast<uint32_t>(DoorLock::Feature::kCredentialsOverTheAirAccess)) != 0;

  switch (attribute_id) {
    case NumberOfTotalUsersSupported::Id:
    case CredentialRulesSupport::Id:
    case NumberOfCredentialsSupportedPerUser::Id:
      return has_user;
    case NumberOfPINUsersSupported::Id:
    case MaxPINCodeLength::Id:
    case MinPINCodeLength::Id:
      return has_pin;
    case NumberOfRFIDUsersSupported::Id:
    case MaxRFIDCodeLength::Id:
    case MinRFIDCodeLength::Id:
      return has_rfid;
    case RequirePINforRemoteOperation::Id:
      return has_pin && has_cota;
    default:
      return true;
  }
}

/***************************************************************************//**
 * Converts a hexadecimal character to its value
 *
 * @param[in] c the character to convert
 *
 * @return the value of the character (0-15), or -1 if it's not a hexadecimal digit
 ******************************************************************************/
static int hex_char_value(char c)
{
  if (c >= '0' && c <= '9') {
    return c - '0';
  }
  if (c >= 'a' && c <= 'f') {
    return c - 'a' + 10;
  }
  if (c >= 'A' && c <= 'F') {
    return c - 'A' + 10;
  }
  return -1;
}

/***************************************************************************//**
 * Constructor for MatterDoorLockSecure
 ******************************************************************************/
MatterDoorLockSecure::MatterDoorLockSecure() :
  MatterDoorLock(),
  feature_map(doorLockSecureSupportedFeatures),
  features_configured(false),
  require_pin_for_remote_operation(false),
  credential_changed_cb(nullptr),
  endpoint_clusters(nullptr),
  door_lock_attributes(nullptr),
  command_handler(nullptr)
{
  ;
}

/***************************************************************************//**
 * Destructor for MatterDoorLockSecure
 ******************************************************************************/
MatterDoorLockSecure::~MatterDoorLockSecure()
{
  this->end();
}

/***************************************************************************//**
 * Initializes the MatterDoorLockSecure instance
 *
 * The Door Lock cluster gets the features selected with setFeatures() or the
 * enable_*() functions - PIN, RFID and user database if none were selected.
 * Credentials Over-the-Air Access is added along with the PIN feature, so that
 * controllers can send a PIN with the lock/unlock commands.
 *
 * @return true if the initialization succeeded, false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::begin()
{
  if (this->initialized) {
    return false;
  }

  uint32_t final_feature_map = this->features_configured ? this->feature_map : doorLockSecureSupportedFeatures;
  if (final_feature_map & static_cast<uint32_t>(DoorLock::Feature::kPinCredential)) {
    final_feature_map |= static_cast<uint32_t>(DoorLock::Feature::kCredentialsOverTheAirAccess);
  }
  bool has_user = (final_feature_map & static_cast<uint32_t>(DoorLock::Feature::kUser)) != 0;

  // Keep only the attributes required by the selected features
  size_t attribute_count = ArraySize(doorLockSecureAttrs);
  EmberAfAttributeMetadata* attributes = (EmberAfAttributeMetadata*)malloc(attribute_count * sizeof(EmberAfAttributeMetadata));
  EmberAfCluster* clusters = (EmberAfCluster*)malloc(sizeof(doorLockSecureEndpointClusters));
  if (attributes == nullptr || clusters == nullptr) {
    free(attributes);
    free(clusters);
    return false;
  }
  uint16_t kept_attribute_count = 0;
  for (size_t i = 0; i < attribute_count; i++) {
    if (is_door_lock_attribute_present(doorLockSecureAttrs[i].attributeId, final_feature_map)) {
      attributes[kept_attribute_count++] = doorLockSecureAttrs[i];
    }
  }
  memcpy(clusters, doorLockSecureEndpointClusters, sizeof(doorLockSecureEndpointClusters));
  clusters[0].attributes = attributes;
  clusters[0].attributeCount = kept_attribute_count;
  if (!has_user) {
    // The user and credential management commands require the User feature
    clusters[0].acceptedCommandList = doorLockSecureIncomingCommands;
    clusters[0].generatedCommandList = nullptr;
  }

  DeviceDoorLockSecure* new_device = new (std::nothrow)DeviceDoorLockSecure("Door lock", final_feature_map);
  if (new_device == nullptr) {
    free(attributes);
    free(clusters);
    return false;
  }
  new_device->SetCredentialChangedCallback(this->credential_changed_cb);

  if (!this->add_door_lock_endpoint(new_device, clusters, ArraySize(doorLockSecureEndpointClusters))) {
    free(attributes);
    free(clusters);
    return false;
  }
  this->endpoint_clusters = clusters;
  this->door_lock_attributes = attributes;

  if (has_user) {
    this->command_handler = new (std::nothrow)DoorLockSecureCommandHandler(new_device->GetEndpointId());
    if (this->command_handler != nullptr) {
      app::CommandHandlerInterfaceRegistry::Instance().RegisterCommandHandler(this->command_handler);
    }
  }

  new_device->SetRequirePinForRemoteOperation(this->require_pin_for_remote_operation);
  return true;
}

/***************************************************************************//**
 * Deinitializes the MatterDoorLockSecure instance
 ******************************************************************************/
void MatterDoorLockSecure::end()
{
  if (!this->initialized) {
    return;
  }
  if (this->command_handler != nullptr) {
    (void)app::CommandHandlerInterfaceRegistry::Instance().UnregisterCommandHandler(this->command_handler);
    delete(this->command_handler);
    this->command_handler = nullptr;
  }
  MatterDoorLock::end();
  free(this->endpoint_clusters);
  free(this->door_lock_attributes);
  this->endpoint_clusters = nullptr;
  this->door_lock_attributes = nullptr;
}

/***************************************************************************//**
 * Selects the Door Lock features - has to be called before begin()
 *
 * @param[in] feature_map the features to enable - a combination of
 *            Feature::kPinCredential, Feature::kRfidCredential and Feature::kUser
 *
 * @return true if the features were selected, false if called after begin()
 *         or with an unsupported feature
 ******************************************************************************/
bool MatterDoorLockSecure::setFeatures(uint32_t feature_map)
{
  if (this->initialized || (feature_map & ~doorLockSecureSupportedFeatures) != 0) {
    return false;
  }
  this->feature_map = feature_map;
  this->features_configured = true;
  return true;
}

/***************************************************************************//**
 * Selects the Door Lock features - has to be called before begin()
 *
 * @param[in] features the features to enable, e.g.
 *            { Feature::kPinCredential, Feature::kUser }
 *
 * @return true if the features were selected, false if called after begin()
 *         or with an unsupported feature
 ******************************************************************************/
bool MatterDoorLockSecure::setFeatures(std::initializer_list<Feature> features)
{
  uint32_t feature_map = 0;
  for (Feature feature : features) {
    feature_map |= static_cast<uint32_t>(feature);
  }
  return this->setFeatures(feature_map);
}

/***************************************************************************//**
 * Enables a Door Lock feature - has to be called before begin()
 *
 * The first call replaces the default features (PIN, RFID and user database),
 * the next ones add to the selection.
 *
 * @param[in] feature the feature to enable
 *
 * @return true if the feature was enabled, false if called after begin()
 ******************************************************************************/
bool MatterDoorLockSecure::enable_feature(Feature feature)
{
  if (this->initialized) {
    return false;
  }
  if (!this->features_configured) {
    this->feature_map = 0;
    this->features_configured = true;
  }
  this->feature_map |= static_cast<uint32_t>(feature);
  return true;
}

/***************************************************************************//**
 * Enables PIN code credentials - has to be called before begin()
 *
 * @return true if the feature was enabled, false if called after begin()
 ******************************************************************************/
bool MatterDoorLockSecure::enable_pin_code()
{
  return this->enable_feature(Feature::kPinCredential);
}

/***************************************************************************//**
 * Enables RFID credentials - has to be called before begin()
 *
 * @return true if the feature was enabled, false if called after begin()
 ******************************************************************************/
bool MatterDoorLockSecure::enable_rfid_credential()
{
  return this->enable_feature(Feature::kRfidCredential);
}

/***************************************************************************//**
 * Enables the user database - has to be called before begin()
 *
 * Controllers manage users and credentials through the user database, and the
 * Door Lock server only accepts credentials that belong to a user - so a PIN
 * sent by a controller with the lock/unlock commands can only be verified with
 * the user database enabled.
 *
 * @return true if the feature was enabled, false if called after begin()
 ******************************************************************************/
bool MatterDoorLockSecure::enable_user_database()
{
  return this->enable_feature(Feature::kUser);
}

/***************************************************************************//**
 * Returns the device instance of the secure door lock
 *
 * @return the device instance
 ******************************************************************************/
DeviceDoorLockSecure* MatterDoorLockSecure::secure_device()
{
  return static_cast<DeviceDoorLockSecure*>(this->door_lock_device);
}

/***************************************************************************//**
 * Provisions a PIN or RFID credential from the sketch
 *
 * Use it e.g. to provision a default code, or to mirror a credential enrolled
 * on a physical keypad or RFID reader. With the user database enabled the
 * credential gets its own user (named e.g. "PIN 1"), as the Door Lock server
 * only accepts credentials that belong to a user.
 *
 * Credentials are stored in RAM only: they're lost on reboot - including the
 * ones provisioned by a controller. Persist and provision them again on boot
 * if they have to be kept.
 *
 * @param[in] type the credential type (CredentialTypeEnum::kPin or kRfid)
 * @param[in] index the 1-based credential index (up to 10)
 * @param[in] data the raw credential bytes (PIN digits as ASCII characters or RFID UID)
 * @param[in] len the length of 'data' in bytes (PIN: 4-8, RFID: 4-20)
 *
 * @return true if the credential was provisioned, false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::set_credential(CredentialTypeEnum type, uint16_t index, const uint8_t* data, uint8_t len)
{
  if (!this->initialized) {
    return false;
  }
  PlatformMgr().LockChipStack();
  bool result = this->secure_device()->SetLocalCredential(type, index, data, len);
  PlatformMgr().UnlockChipStack();
  return result;
}

/***************************************************************************//**
 * Clears a PIN or RFID credential - also removes the user it belonged to if it
 * was the user's last credential
 *
 * @param[in] type the credential type (CredentialTypeEnum::kPin or kRfid)
 * @param[in] index the 1-based credential index
 *
 * @return true if the credential was cleared (or was not set), false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::clear_credential(CredentialTypeEnum type, uint16_t index)
{
  if (!this->initialized) {
    return false;
  }
  PlatformMgr().LockChipStack();
  bool result = this->secure_device()->ClearLocalCredential(type, index);
  PlatformMgr().UnlockChipStack();
  return result;
}

/***************************************************************************//**
 * Provisions a PIN code from the sketch - see set_credential()
 *
 * @param[in] pin_code the PIN code - 4 to 8 decimal digits, e.g. "1234"
 * @param[in] index the 1-based credential index
 *
 * @return true if the PIN code was provisioned, false if it's invalid or
 *         could not be stored
 ******************************************************************************/
bool MatterDoorLockSecure::set_pin_code(const String& pin_code, uint16_t index)
{
  size_t length = pin_code.length();
  if (length < DeviceDoorLockSecure::kMinPinCodeLength || length > DeviceDoorLockSecure::kMaxPinCodeLength) {
    return false;
  }
  for (size_t i = 0; i < length; i++) {
    if (pin_code[i] < '0' || pin_code[i] > '9') {
      return false;
    }
  }
  return this->set_credential(CredentialTypeEnum::kPin, index, reinterpret_cast<const uint8_t*>(pin_code.c_str()), static_cast<uint8_t>(length));
}

/***************************************************************************//**
 * Provisions an RFID credential from the sketch - see set_credential()
 *
 * @param[in] rfid_code the RFID tag UID as a hexadecimal string, 4 to 20 bytes
 *            long, e.g. "deadbeef"
 * @param[in] index the 1-based credential index
 *
 * @return true if the RFID credential was provisioned, false if it's invalid
 *         or could not be stored
 ******************************************************************************/
bool MatterDoorLockSecure::set_rfid_code(const String& rfid_code, uint16_t index)
{
  size_t length = rfid_code.length();
  if ((length % 2) != 0
      || length < 2u * DeviceDoorLockSecure::kMinRfidCodeLength
      || length > 2u * DeviceDoorLockSecure::kMaxRfidCodeLength) {
    return false;
  }
  uint8_t uid[DeviceDoorLockSecure::kMaxRfidCodeLength];
  for (size_t i = 0; i < length / 2; i++) {
    int high = hex_char_value(rfid_code[2 * i]);
    int low = hex_char_value(rfid_code[2 * i + 1]);
    if (high < 0 || low < 0) {
      return false;
    }
    uid[i] = static_cast<uint8_t>((high << 4) | low);
  }
  return this->set_credential(CredentialTypeEnum::kRfid, index, uid, static_cast<uint8_t>(length / 2));
}

/***************************************************************************//**
 * Clears a PIN code - see clear_credential()
 *
 * @param[in] index the 1-based credential index
 *
 * @return true if the PIN code was cleared (or was not set), false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::clear_pin_code(uint16_t index)
{
  return this->clear_credential(CredentialTypeEnum::kPin, index);
}

/***************************************************************************//**
 * Clears an RFID credential - see clear_credential()
 *
 * @param[in] index the 1-based credential index
 *
 * @return true if the RFID credential was cleared (or was not set), false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::clear_rfid_code(uint16_t index)
{
  return this->clear_credential(CredentialTypeEnum::kRfid, index);
}

/***************************************************************************//**
 * Reports that a credential presented locally unlocked the door
 *
 * The sketch matches the presented credential (e.g. a scanned RFID tag)
 * against the provisioned ones itself, then calls this function: the door is
 * unlocked and controllers get a LockOperation event telling which credential
 * and user unlocked it.
 *
 * @param[in] type the credential type that was matched (CredentialTypeEnum::kPin or kRfid)
 * @param[in] index the 1-based index of the matching provisioned credential
 *
 * @return true if the door was unlocked, false if the credential is not set
 *         or its user is disabled
 ******************************************************************************/
bool MatterDoorLockSecure::report_credential_unlock(CredentialTypeEnum type, uint16_t index)
{
  if (!this->initialized) {
    return false;
  }
  PlatformMgr().LockChipStack();
  bool result = this->secure_device()->ReportCredentialUnlock(type, index);
  PlatformMgr().UnlockChipStack();
  return result;
}

/***************************************************************************//**
 * Reports that a PIN code entered locally unlocked the door - see
 * report_credential_unlock()
 *
 * @param[in] index the 1-based index of the matching PIN code
 *
 * @return true if the door was unlocked, false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::report_pin_unlock(uint16_t index)
{
  return this->report_credential_unlock(CredentialTypeEnum::kPin, index);
}

/***************************************************************************//**
 * Reports that an RFID tag presented locally unlocked the door - see
 * report_credential_unlock()
 *
 * @param[in] index the 1-based index of the matching RFID credential
 *
 * @return true if the door was unlocked, false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::report_rfid_unlock(uint16_t index)
{
  return this->report_credential_unlock(CredentialTypeEnum::kRfid, index);
}

/***************************************************************************//**
 * Sets whether controllers have to send a valid PIN code with the lock/unlock
 * commands (RequirePINforRemoteOperation attribute)
 *
 * Controllers like Home Assistant ask for a PIN code only when it's required.
 * Only effective with the PIN feature enabled. Controllers can also change it.
 *
 * @param[in] require_pin true to require a PIN code, false otherwise
 ******************************************************************************/
void MatterDoorLockSecure::set_require_pin_for_remote_operation(bool require_pin)
{
  this->require_pin_for_remote_operation = require_pin;
  if (!this->initialized) {
    return;
  }
  PlatformMgr().LockChipStack();
  this->secure_device()->SetRequirePinForRemoteOperation(require_pin);
  PlatformMgr().UnlockChipStack();
}

/***************************************************************************//**
 * Tells whether controllers have to send a valid PIN code with the lock/unlock
 * commands
 *
 * @return true if a PIN code is required, false otherwise
 ******************************************************************************/
bool MatterDoorLockSecure::get_require_pin_for_remote_operation()
{
  if (!this->initialized) {
    return this->require_pin_for_remote_operation;
  }
  return this->secure_device()->GetRequirePinForRemoteOperation();
}

/***************************************************************************//**
 * Sets the callback that's called whenever a credential is provisioned or
 * cleared - by a controller or by the sketch
 *
 * The callback runs with the Matter stack locked: it must return quickly and
 * must not call the functions of the door lock.
 *
 * @param[in] credential_changed_cb the callback to call
 ******************************************************************************/
void MatterDoorLockSecure::set_credential_changed_callback(void (*credential_changed_cb)(CredentialTypeEnum type, uint16_t index))
{
  this->credential_changed_cb = credential_changed_cb;
  if (!this->initialized) {
    return;
  }
  PlatformMgr().LockChipStack();
  this->secure_device()->SetCredentialChangedCallback(credential_changed_cb);
  PlatformMgr().UnlockChipStack();
}
