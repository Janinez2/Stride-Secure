
// src/App.tsx

import { useRef, useState, type FormEvent } from "react";
import {
  connectToArduino,
  disconnectFromArduino,
  reconnectToArduino,
  sendCommand,
  sendDistanceSettings,
  isBluetoothSupported,
  type Telemetry,
} from "./ble";

import "./App.css";

type TelemetryRecord = Telemetry & {
  timestamp_utc: string;
};

const csvColumns: (keyof TelemetryRecord)[] = [
  "timestamp_utc",
  "distance_cm",
  "average_cm",
  "tilt_status",
  "tilt_degrees",
  "fall_detected",
  "out_of_range_count",
];

function escapeCsvField(value: string | number | boolean): string {
  return `"${String(value).replace(/"/g, '""')}"`;
}

function App() {
  const [connected, setConnected] = useState(false);
  const [connecting, setConnecting] = useState(false);
  const [hasSelectedDevice, setHasSelectedDevice] = useState(false);

  const [deviceName, setDeviceName] = useState("");

  const [status, setStatus] = useState("Disconnected");

  const [telemetry, setTelemetry] =
    useState<Telemetry | null>(null);

  const telemetryHistory = useRef<TelemetryRecord[]>([]);
  const [recordedCount, setRecordedCount] = useState(0);

  const [lastUpdated, setLastUpdated] =
    useState<string>("--");

  const [commandBusy, setCommandBusy] = useState(false);
  const [targetDistanceInput, setTargetDistanceInput] = useState("25");
  const [standardDeviationInput, setStandardDeviationInput] =
    useState("15");
  const [distanceSettingsBusy, setDistanceSettingsBusy] =
    useState(false);

  const recordTelemetry = (data: Telemetry) => {
    const receivedAt = new Date();
    setTelemetry(data);
    setLastUpdated(receivedAt.toLocaleTimeString());
    telemetryHistory.current.push({
      timestamp_utc: receivedAt.toISOString(),
      ...data,
    });
    setRecordedCount(telemetryHistory.current.length);
  };

  const exportCsv = () => {
    if (telemetryHistory.current.length === 0) return;

    const rows = telemetryHistory.current.map((record) =>
      csvColumns
        .map((column) => escapeCsvField(record[column]))
        .join(",")
    );
    const csv = [
      csvColumns.map(escapeCsvField).join(","),
      ...rows,
    ].join("\r\n");
    const blob = new Blob(["\uFEFF", csv], {
      type: "text/csv;charset=utf-8",
    });
    const downloadUrl = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = downloadUrl;
    link.download = `stride-secure-${new Date()
      .toISOString()
      .replace(/[:.]/g, "-")}.csv`;
    document.body.appendChild(link);
    link.click();
    link.remove();
    window.setTimeout(() => URL.revokeObjectURL(downloadUrl), 1000);
  };

  const clearTelemetryHistory = () => {
    telemetryHistory.current = [];
    setRecordedCount(0);
  };

  // Connect to Arduino.
  const handleConnect = async () => {
    try {
      setConnecting(true);
      setStatus("Connecting...");

      const name = await connectToArduino(
        recordTelemetry,
        () => {
          setConnected(false);
          setTelemetry(null);
          setStatus("Device disconnected. Reconnect to continue.");
        }
      );

      setDeviceName(name);
      setHasSelectedDevice(true);
      setConnected(true);
      setStatus("Connected");
    } catch (error) {
      console.error(error);

      setStatus(
        error instanceof Error
          ? error.message
          : "Connection failed"
      );
    } finally {
      setConnecting(false);
    }
  };

  const handleReconnect = async () => {
    try {
      setConnecting(true);
      setStatus("Reconnecting...");

      await reconnectToArduino(recordTelemetry);

      setConnected(true);
      setStatus("Connected");
    } catch (error) {
      console.error(error);
      setConnected(false);
      setStatus(
        error instanceof Error
          ? error.message
          : "Reconnection failed"
      );
    } finally {
      setConnecting(false);
    }
  };

  // Disconnect from Arduino.
  const handleDisconnect = () => {
    disconnectFromArduino();

    setConnected(false);
    setHasSelectedDevice(false);
    setDeviceName("");
    setTelemetry(null);
    setStatus("Disconnected");
  };

  // Send LED commands.
  const handleCommand = async (command: string) => {
    try {
      setCommandBusy(true);

      await sendCommand(command);

      setStatus(`Command sent: ${command}`);
    } catch (error) {
      console.error(error);

      setStatus(
        error instanceof Error
          ? error.message
          : "Command failed"
      );
    } finally {
      setCommandBusy(false);
    }
  };

  const handleDistanceSettingsSubmit = async (
    event: FormEvent<HTMLFormElement>
  ) => {
    event.preventDefault();

    const targetDistance = Number(targetDistanceInput);
    const standardDeviation = Number(standardDeviationInput);
    const maximumDistance = targetDistance + standardDeviation;
    if (
      !Number.isFinite(targetDistance) ||
      !Number.isFinite(standardDeviation) ||
      !Number.isFinite(maximumDistance) ||
      targetDistance < 0 ||
      standardDeviation < 0
    ) {
      setStatus("Distance and standard deviation must be non-negative.");
      return;
    }

    try {
      setDistanceSettingsBusy(true);
      await sendDistanceSettings(targetDistance, standardDeviation);
      const minimumDistance = Math.max(
        0,
        targetDistance - standardDeviation
      );
      setStatus(
        `Allowed distance range set to ${minimumDistance} to ${maximumDistance} cm`
      );
    } catch (error) {
      console.error(error);
      setStatus(
        error instanceof Error
          ? error.message
          : "Failed to send distance settings"
      );
    } finally {
      setDistanceSettingsBusy(false);
    }
  };

  const distance = telemetry?.distance_cm;
  const averageDistance = telemetry?.average_cm;

  return (
    <div className="app">
      <header className="header">
        <div>
          <h1>STRIDE SECURE</h1>
          <p>Device Monitoring & Control</p>
        </div>

        <div
          className={`connection-indicator ${
            connected ? "online" : "offline"
          }`}
        >
          <span className="status-dot" />
          {connected ? "Connected" : "Disconnected"}
        </div>
      </header>

      <main className="dashboard">
        {/* Device Connection */}
        <section className="card connection-card">
          <div className="section-heading">
            <h2>Device Connection</h2>
            <span className="device-icon">BLE</span>
          </div>

          <p className="description">
            Connect to your Arduino using Bluetooth Low Energy.
          </p>

          <div className="device-info">
            <span className="label">Device</span>
            <strong>
              {connected ? deviceName : "No device connected"}
            </strong>
          </div>

          <div className="device-info">
            <span className="label">Status</span>
            <strong>{status}</strong>
          </div>

          {!connected ? (
            <button
              className="primary-button"
              onClick={
                hasSelectedDevice ? handleReconnect : handleConnect
              }
              disabled={
                connecting || !isBluetoothSupported()
              }
            >
              {connecting
                ? hasSelectedDevice
                  ? "Reconnecting..."
                  : "Connecting..."
                : hasSelectedDevice
                  ? "Reconnect"
                  : "Find & Connect Device"}
            </button>
          ) : (
            <button
              className="disconnect-button"
              onClick={handleDisconnect}
            >
              Disconnect
            </button>
          )}

          {!isBluetoothSupported() && (
            <p className="warning">
              Web Bluetooth is unavailable in this browser.
              Try Chrome on desktop or a compatible iOS browser.
            </p>
          )}
        </section>

        {/* Device Controls */}
        <section className="card">
          <div className="section-heading">
            <h2>Device Controls</h2>
          </div>

          <p className="description">
            Control the Arduino onboard LED.
          </p>

          <div className="controls">
            <button
              className="primary-button"
              disabled={!connected || commandBusy}
              onClick={() => handleCommand("LED_ON")}
            >
              Turn LED ON
            </button>

            <button
              className="secondary-button"
              disabled={!connected || commandBusy}
              onClick={() => handleCommand("LED_OFF")}
            >
              Turn LED OFF
            </button>
          </div>
        </section>

        {/* Distance Target and Allowed Range */}
        <section className="card">
          <div className="section-heading">
            <h2>Distance Target & Range</h2>
          </div>

          <p className="description">
            Set your target distance and the allowed variation around it.
            The lower end of the range cannot be less than 0 cm.
          </p>

          <form
            className="threshold-form"
            onSubmit={handleDistanceSettingsSubmit}
          >
            <div className="distance-settings-controls">
              <label className="distance-setting-field">
                Target distance (cm)
                <input
                  id="target-distance"
                  type="number"
                  min="0"
                  step="any"
                  value={targetDistanceInput}
                  onChange={(event) =>
                    setTargetDistanceInput(event.target.value)
                  }
                  required
                />
              </label>
              <label className="distance-setting-field">
                Standard deviation (cm)
                <input
                  id="distance-standard-deviation"
                  type="number"
                  min="0"
                  step="any"
                  value={standardDeviationInput}
                  onChange={(event) =>
                    setStandardDeviationInput(event.target.value)
                  }
                  required
                />
              </label>
              <button
                className="primary-button"
                type="submit"
                disabled={!connected || distanceSettingsBusy}
              >
                {distanceSettingsBusy
                  ? "Saving..."
                  : "Set Distance Range"}
              </button>
            </div>
          </form>
        </section>

        {/* Sensor Dashboard */}
        <section className="card sensor-section">
          <div className="section-heading">
            <h2>Sensor Dashboard</h2>
            <span className="live-label">
              {connected ? "LIVE" : "OFFLINE"}
            </span>
          </div>

          <div className="sensor-grid">
            <div className="sensor-card">
              <span className="sensor-label">
                Distance
              </span>

              <div className="sensor-value">
                {distance === undefined
                  ? "--"
                  : distance < 0
                  ? "N/A"
                  : distance.toFixed(1)}
              </div>

              <span className="sensor-unit">cm</span>
            </div>

            <div className="sensor-card">
              <span className="sensor-label">
                Average Distance
              </span>

              <div className="sensor-value">
                {averageDistance === undefined
                  ? "--"
                  : averageDistance < 0
                  ? "N/A"
                  : averageDistance.toFixed(1)}
              </div>

              <span className="sensor-unit">cm</span>
            </div>

            <div className="sensor-card">
              <span className="sensor-label">
                Out-of-Range Count
              </span>

              <div className="sensor-value">
                {telemetry?.out_of_range_count ?? "--"}
              </div>
            </div>

            <div className="sensor-card">
              <span className="sensor-label">
                Tilt Status
              </span>

              <div className="sensor-value">
                {telemetry?.tilt_status ?? "--"}
              </div>
            </div>

            <div className="sensor-card">
              <span className="sensor-label">
                Tilt Angle
              </span>

              <div className="sensor-value">
                {telemetry?.tilt_degrees === undefined
                  ? "--"
                  : telemetry.tilt_degrees < 0
                    ? "N/A"
                    : telemetry.tilt_degrees.toFixed(1)}
              </div>

              <span className="sensor-unit">degrees</span>
            </div>

            <div
              className={`sensor-card fall-status-card ${
                telemetry?.fall_detected ? "fall-active" : ""
              }`}
              role="status"
              aria-live="polite"
            >
              <span className="sensor-label">
                Fall Detection
              </span>

              <div className="sensor-value">
                {telemetry
                  ? telemetry.fall_detected
                    ? "Fall detected"
                    : "No fall detected"
                  : "--"}
              </div>
            </div>
          </div>

          <div className="updated">
            Last updated: {lastUpdated}
          </div>

          <div className="csv-export">
            <div>
              <strong>{recordedCount}</strong>
              <span>
                {" "}
                readings collected in this tab
              </span>
            </div>
            <div className="csv-actions">
              <button
                className="secondary-button"
                onClick={clearTelemetryHistory}
                disabled={recordedCount === 0}
              >
                Clear Data
              </button>
              <button
                className="primary-button"
                onClick={exportCsv}
                disabled={recordedCount === 0}
              >
                Export CSV
              </button>
            </div>
          </div>
        </section>
      </main>

      <footer>
        <p>Stride Secure | BLE Device Interface</p>
      </footer>
    </div>
  );
}

export default App;
