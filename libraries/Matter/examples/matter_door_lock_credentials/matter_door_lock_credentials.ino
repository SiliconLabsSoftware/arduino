/*
   Matter door lock with PIN/RFID credentials example

   The example demonstrates how to use the Arduino Matter API to build a door lock that supports
   PIN and RFID credentials with a user database, using the MatterDoorLockSecure class.

   - A Matter controller can add, change or remove users, PIN codes and RFID tags with the
     standard Door Lock user/credential commands.
   - The sketch requires a PIN code for remote lock/unlock - controllers like Home Assistant then
     ask for it, and the door lock checks it against the provisioned PIN codes.
   - The sketch provisions a default PIN code and RFID tag on boot with set_pin_code() and
     set_rfid_code().
   - As this example has no RFID reader, presenting the RFID tag is simulated over Serial: type
     'deadbeef' and press enter. On real hardware, read the tag's UID from an RFID/NFC reader,
     match it against your tags and call report_rfid_unlock() the same way.

   Credentials are stored in RAM only: all of them - including the ones added by a controller -
   are lost on reboot. Persist them (e.g. with the EEPROM library from the credential changed
   callback) and provision them again in setup() if they have to be kept.

   The device has to be commissioned to a Matter hub first.

   Compatible boards:
   - Arduino Nano Matter
   - SparkFun Thing Plus MGM240P
   - xG24 Explorer Kit
   - xG24 Dev Kit
   - Seeed Studio XIAO MG24 (Sense)

   Author: Ludovic Boué
 */
#include <Matter.h>
#include <MatterDoorLockSecure.h>

MatterDoorLockSecure matter_door_lock;

// Example credentials provisioned on boot - change them before using the sketch on a real lock
const char* default_pin_code = "1234";
const char* default_rfid_code = "deadbeef";

void on_credential_changed(MatterDoorLockSecure::CredentialTypeEnum type, uint16_t index);
void read_simulated_rfid_tag();

void setup()
{
  Serial.begin(115200);
  Matter.set_product_name("Matter door lock");
  Matter.begin();

  // Select the Door Lock features before begin() - all three are enabled by default
  matter_door_lock.enable_pin_code();
  matter_door_lock.enable_rfid_credential();
  matter_door_lock.enable_user_database();
  // Controllers have to send a valid PIN code with remote lock/unlock commands
  matter_door_lock.set_require_pin_for_remote_operation(true);
  matter_door_lock.set_credential_changed_callback(on_credential_changed);
  matter_door_lock.begin();

  Serial.println("Matter door lock with PIN/RFID credentials");

  if (!Matter.isDeviceCommissioned()) {
    Serial.println("Matter device is not commissioned");
    Serial.println("Commission it to your Matter hub with the manual pairing code or QR code");
    Serial.printf("Manual pairing code: %s\n", Matter.getManualPairingCode().c_str());
    Serial.printf("QR code URL: %s\n", Matter.getOnboardingQRCodeUrl().c_str());
  }
  while (!Matter.isDeviceCommissioned()) {
    delay(200);
  }

  Serial.println("Waiting for Thread network...");
  while (!Matter.isDeviceThreadConnected()) {
    delay(200);
  }
  Serial.println("Connected to Thread network");

  Serial.println("Waiting for Matter device discovery...");
  while (!matter_door_lock.is_online()) {
    delay(200);
  }
  Serial.println("Matter device is now online");

  // Provision the default credentials at index 1 - each one gets its own user ("PIN 1", "RFID 1")
  if (matter_door_lock.set_pin_code(default_pin_code)) {
    Serial.printf("PIN code '%s' provisioned\n", default_pin_code);
  }
  if (matter_door_lock.set_rfid_code(default_rfid_code)) {
    Serial.printf("RFID tag '%s' provisioned\n", default_rfid_code);
  }
  Serial.printf("Type '%s' and press enter to simulate presenting the RFID tag\n", default_rfid_code);
}

void loop()
{
  static bool locked_last = false;
  bool locked = matter_door_lock.is_locked();
  if (locked != locked_last) {
    locked_last = locked;
    Serial.println(locked ? "Locked" : "Unlocked");
  }

  read_simulated_rfid_tag();
}

// Called whenever a credential is provisioned or cleared, by a controller or by the sketch.
// It runs with the Matter stack locked: keep it short and don't call the door lock's functions here.
void on_credential_changed(MatterDoorLockSecure::CredentialTypeEnum type, uint16_t index)
{
  Serial.printf("Credential changed: %s %u\n",
                (type == MatterDoorLockSecure::CredentialTypeEnum::kPin) ? "PIN" : "RFID", index);
}

// Reads a simulated RFID tag UID typed over Serial and unlocks the door if it matches the
// provisioned tag - controllers see which credential and user unlocked it
void read_simulated_rfid_tag()
{
  if (!Serial.available()) {
    return;
  }
  String line = Serial.readStringUntil('\n');
  line.trim();
  if (line.length() == 0) {
    return;
  }
  if (line.equalsIgnoreCase(default_rfid_code)) {
    Serial.println("RFID tag recognized - unlocking");
    if (!matter_door_lock.report_rfid_unlock(1)) {
      Serial.println("RFID unlock rejected");
    }
  } else {
    Serial.println("RFID tag not recognized");
  }
}
