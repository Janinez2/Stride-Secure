
// src/App.tsx

import { useState, type FormEvent } from "react";
import {
  connectToArduino,
  disconnectFromArduino,
  sendCommand,
  sendStandardDeviation,
  sendThreshold,
  isBluetoothSupported,
  type Telemetry,
} from "./ble";

import "./App.css";

function App() {
  const [connected, setConnected] = useState(false);
  const [connecting, setConnecting] = useState(false);

  const [deviceName, setDeviceName] = useState("");

  const [status, setStatus] = useState("Disconnected");

  const [telemetry, setTelemetry] =
    useState<Telemetry | null>(null);

  const [telemetryHistory, setTelemetryHistory] =
    useState<Array<Telemetry & { receivedAt: string }>>([]);

  const [lastUpdated, setLastUpdated] =
    useState<string>("--");

  const [commandBusy, setCommandBusy] = useState(false);
  const [thresholdInput, setThresholdInput] = useState("40");
  const [thresholdBusy, setThresholdBusy] = useState(false);
  const [standardDeviationInput, setStandardDeviationInput] =
    useState("15");
  const [standardDeviationBusy, setStandardDeviationBusy] =
    useState(false);

  // Connect to Arduino.
  const handleConnect = async () => {
    try {
      setConnecting(true);
      setStatus("Connecting...");

      const name = await connectToArduino(
        (data) => {
          setTelemetry(data);
          setTelemetryHistory((history) => [
            ...history,
            { ...data, receivedAt: new Date().toISOString() },
          ]);
          setLastUpdated(
            new Date().toLocaleTimeString()
          );
        },
        () => {
          setConnected(false);
          setDeviceName("");
          setTelemetry(null);
          setStatus("Disconnected");
        }
      );

      setDeviceName(name);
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

  // Disconnect from Arduino.
  const handleDisconnect = () => {
    disconnectFromArduino();

    setConnected(false);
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

  const handleThresholdSubmit = async (
    event: FormEvent<HTMLFormElement>
  ) => {
    event.preventDefault();

    const threshold = Number(thresholdInput);
    if (!Number.isFinite(threshold) || threshold < 0) {
      setStatus("Enter a valid non-negative threshold.");
      return;
    }

    try {
      setThresholdBusy(true);
      await sendThreshold(threshold);
      setStatus(`Distance threshold set to ${threshold} cm`);
    } catch (error) {
      console.error(error);
      setStatus(
        error instanceof Error
          ? error.message
          : "Failed to send threshold"
      );
    } finally {
      setThresholdBusy(false);
    }
  };

  const handleStandardDeviationSubmit = async (
    event: FormEvent<HTMLFormElement>
  ) => {
    event.preventDefault();

    const standardDeviation = Number(standardDeviationInput);
    if (
      !Number.isFinite(standardDeviation) ||
      standardDeviation < 0
    ) {
      setStatus("Enter a valid non-negative standard deviation.");
      return;
    }

    try {
      setStandardDeviationBusy(true);
      await sendStandardDeviation(standardDeviation);
      setStatus(
        `Distance standard deviation set to ${standardDeviation} cm`
      );
    } catch (error) {
      console.error(error);
      setStatus(
        error instanceof Error
          ? error.message
          : "Failed to send standard deviation"
      );
    } finally {
      setStandardDeviationBusy(false);
    }
  };

  const distance = telemetry?.distance_cm;
  const averageDistance = telemetry?.average_cm;

  const handleExportCsv = () => {
    const columns = [
      "received_at",
      "distance_cm",
      "average_cm",
      "tilt_degrees",
      "tilt_status",
      "over_count",
      "fall_detected",
    ];
    const escapeCsvValue = (value: string | number | boolean) =>
      `"${String(value).replace(/"/g, '""')}"`;
    const rows = telemetryHistory.map((record) => [
      record.receivedAt,
      record.distance_cm,
      record.average_cm,
      record.tilt_degrees,
      record.tilt_status,
      record.over_count,
      record.fall_detected ?? "",
    ]);
    const csv = [
      columns.map(escapeCsvValue).join(","),
      ...rows.map((row) => row.map(escapeCsvValue).join(",")),
    ].join("\r\n");
    const blob = new Blob(["\uFEFF", csv], {
      type: "text/csv;charset=utf-8",
    });
    const url = URL.createObjectURL(blob);
    const link = document.createElement("a");
    link.href = url;
    link.download = `stride-secure-telemetry-${new Date()
      .toISOString()
      .replace(/[:.]/g, "-")}.csv`;
    document.body.appendChild(link);
    link.click();
    link.remove();
    window.setTimeout(() => URL.revokeObjectURL(url), 0);
  };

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
              onClick={handleConnect}
              disabled={
                connecting || !isBluetoothSupported()
              }
            >
              {connecting
                ? "Connecting..."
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

        {/* Distance Threshold */}
        <section className="card">
          <div className="section-heading">
            <h2>Distance Threshold</h2>
          </div>

          <p className="description">
            The distance indicator flashes when the measured distance
            exceeds the threshold plus the standard deviation.
          </p>

          <form
            className="threshold-form"
            onSubmit={handleThresholdSubmit}
          >
            <label htmlFor="distance-threshold">
              Threshold (cm)
            </label>
            <div className="threshold-controls">
              <input
                id="distance-threshold"
                type="number"
                min="0"
                step="any"
                value={thresholdInput}
                onChange={(event) =>
                  setThresholdInput(event.target.value)
                }
                required
              />
              <button
                className="primary-button"
                type="submit"
                disabled={!connected || thresholdBusy}
              >
                {thresholdBusy ? "Sending..." : "Set Threshold"}
              </button>
            </div>
          </form>

          <form
            className="threshold-form"
            onSubmit={handleStandardDeviationSubmit}
          >
            <label htmlFor="distance-standard-deviation">
              Standard deviation (cm)
            </label>
            <div className="threshold-controls">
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
              <button
                className="primary-button"
                type="submit"
                disabled={!connected || standardDeviationBusy}
              >
                {standardDeviationBusy
                  ? "Sending..."
                  : "Set Standard Deviation"}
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
                Tilt Degrees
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

            <div className="sensor-card">
              <span className="sensor-label">
                Distance Past Threshold Count
              </span>

              <div className="sensor-value">
                {telemetry?.over_count ?? "--"}
              </div>
            </div>

            <div className="sensor-card">
              <span className="sensor-label">
                Fall Detection
              </span>

              <div
                className={`sensor-value ${
                  telemetry?.fall_detected
                    ? "fall-detected"
                    : "fall-clear"
                }`}
              >
                {telemetry?.fall_detected === undefined
                  ? "--"
                  : telemetry.fall_detected
                  ? "Possible fall"
                  : "No alert"}
              </div>
            </div>

            <div className="sensor-card tilt-status-card">
              <span className="sensor-label">
                Tilt Status
              </span>

              <div className="sensor-value">
                {telemetry?.tilt_status ?? "--"}
              </div>
            </div>
          </div>

          <div className="updated">
            Last updated: {lastUpdated}
          </div>

          <button
            className="secondary-button"
            onClick={handleExportCsv}
            disabled={telemetryHistory.length === 0}
          >
            Export CSV ({telemetryHistory.length} records)
          </button>
        </section>
      </main>

      <footer>
        <p>Stride Secure | BLE Device Interface</p>
      </footer>
    </div>
  );
}

export default App;
