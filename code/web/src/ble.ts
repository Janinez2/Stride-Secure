
// src/ble.ts

// These UUIDs must match the Arduino firmware.
export const SERVICE_UUID =
  "12345678-1234-5678-1234-56789abcdef0";

export const COMMAND_UUID =
  "12345678-1234-5678-1234-56789abcdef1";

export const TELEMETRY_UUID =
  "12345678-1234-5678-1234-56789abcdef2";

export const THRESHOLD_UUID =
  "12345678-1234-5678-1234-56789abcdef3";

// Sensor data received from Arduino.
export interface Telemetry {
  distance_cm: number;
  average_cm: number;
  tilt_status: string;
  tilt_degrees: number;
  fall_detected: boolean;
  out_of_range_count: number;
}

let device: BluetoothDevice | null = null;
let commandCharacteristic:
  | BluetoothRemoteGATTCharacteristic
  | null = null;

let telemetryCharacteristic:
  | BluetoothRemoteGATTCharacteristic
  | null = null;

let thresholdCharacteristic:
  | BluetoothRemoteGATTCharacteristic
  | null = null;

let onTelemetryCallback: ((data: Telemetry) => void) | null = null;
let onDisconnectCallback: (() => void) | null = null;

const decoder = new TextDecoder();

function handleTelemetry(event: Event): void {
  const characteristic =
    event.target as BluetoothRemoteGATTCharacteristic;
  const value = characteristic.value;

  if (!value || !onTelemetryCallback) return;

  try {
    const message = decoder.decode(value);
    const data = JSON.parse(message) as Telemetry;

    if (
      typeof data.distance_cm !== "number" ||
      typeof data.average_cm !== "number" ||
      typeof data.tilt_status !== "string" ||
      typeof data.tilt_degrees !== "number" ||
      typeof data.fall_detected !== "boolean" ||
      typeof data.out_of_range_count !== "number"
    ) {
      throw new Error("Invalid telemetry format.");
    }

    onTelemetryCallback(data);
  } catch (error) {
    console.error("Telemetry parsing error:", error);
  }
}

function clearCharacteristics(): void {
  telemetryCharacteristic?.removeEventListener(
    "characteristicvaluechanged",
    handleTelemetry
  );
  commandCharacteristic = null;
  telemetryCharacteristic = null;
  thresholdCharacteristic = null;
}

function handleGattDisconnected(): void {
  clearCharacteristics();
  onDisconnectCallback?.();
}

async function discoverServices(
  onTelemetry: (data: Telemetry) => void
): Promise<void> {
  if (!device?.gatt) {
    throw new Error("No BLE device selected.");
  }

  const server = device.gatt.connected
    ? device.gatt
    : await device.gatt.connect();
  const service = await server.getPrimaryService(SERVICE_UUID);

  commandCharacteristic =
    await service.getCharacteristic(COMMAND_UUID);
  telemetryCharacteristic =
    await service.getCharacteristic(TELEMETRY_UUID);
  thresholdCharacteristic =
    await service.getCharacteristic(THRESHOLD_UUID);

  onTelemetryCallback = onTelemetry;

  await telemetryCharacteristic.startNotifications();

  telemetryCharacteristic.addEventListener(
    "characteristicvaluechanged",
    handleTelemetry
  );
}

// Check browser support.
export function isBluetoothSupported(): boolean {
  return (
    typeof navigator !== "undefined" &&
    "bluetooth" in navigator
  );
}

// Connect to the Arduino.
export async function connectToArduino(
  onTelemetry: (data: Telemetry) => void,
  onDisconnect: () => void
): Promise<string> {
  if (!isBluetoothSupported()) {
    throw new Error(
      "Web Bluetooth is not supported in this browser."
    );
  }

  // Open the browser's Bluetooth device chooser.
  device = await navigator.bluetooth.requestDevice({
    filters: [{ services: [SERVICE_UUID] }],
  });

  onDisconnectCallback = onDisconnect;
  device.addEventListener("gattserverdisconnected", handleGattDisconnected);

  if (!device.gatt) {
    throw new Error("Bluetooth GATT is unavailable.");
  }

  await discoverServices(onTelemetry);

  return device.name || "Arduino";
}

// Reconnect to the selected device and rediscover its GATT services.
export async function reconnectToArduino(
  onTelemetry: (data: Telemetry) => void
): Promise<void> {
  await discoverServices(onTelemetry);
}

// Send a command to Arduino.
export async function sendCommand(
  command: string
): Promise<void> {
  if (!commandCharacteristic) {
    throw new Error("Arduino is not connected.");
  }

  const encoded = new TextEncoder().encode(command);

  await commandCharacteristic.writeValueWithResponse(
    encoded
  );
}

// Send the target distance and allowed standard deviation in centimeters.
export async function sendDistanceSettings(
  targetDistance: number,
  standardDeviation: number
): Promise<void> {
  if (!thresholdCharacteristic) {
    throw new Error("Arduino is not connected.");
  }

  const encoded = new TextEncoder().encode(
    `${targetDistance},${standardDeviation}`
  );

  await thresholdCharacteristic.writeValueWithResponse(
    encoded
  );
}

// Disconnect from Arduino.
export function disconnectFromArduino(): void {
  clearCharacteristics();
  onTelemetryCallback = null;
  onDisconnectCallback = null;

  if (device?.gatt?.connected) {
    device.gatt.disconnect();
  }

  device = null;
}
