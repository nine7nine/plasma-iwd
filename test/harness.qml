/*
 *  plasma-iwd — headless backend exercise harness (for sanitizer / smoke runs).
 *  Copyright 2026 and contributors — GPL-3.0-or-later
 *
 *  Talks to the live iwd on the system bus: enumerates devices, reads the
 *  station / network / known-network models, runs one scan, then quits cleanly
 *  so LeakSanitizer's end-of-run check executes. See test/run-asan.sh.
 */

import QtQuick
import io.github.iwd.backend

QtObject {
    id: rootObj
    property var backend: IwdManager {}
    property var scanTimer: null

    Component.onCompleted: {
        const settle = Qt.createQmlObject(
            'import QtQuick; Timer { interval: 1200; running: true; repeat: false }', rootObj);
        settle.triggered.connect(function () {
            const devices = rootObj.backend.devices;
            console.log("available=" + rootObj.backend.available + " devices=" + devices.length);
            if (devices.length === 0) {
                Qt.quit();
                return;
            }
            const dev = devices[0];
            const s = dev.station;
            console.log("device=" + dev.name + " adapter=" + dev.adapterName
                        + " modes=" + JSON.stringify(dev.supportedModes));
            if (!s) {
                Qt.quit();
                return;
            }
            console.log("station state=" + s.state + " connectedTo='" + s.connectedNetworkName
                        + "' networks=" + s.networks.count()
                        + " known=" + rootObj.backend.knownNetworks.count());
            // DPP (Easy Connect) readout — properties only, never starts a session.
            console.log("dpp=" + (dev.dpp ? ("present started=" + dev.dpp.started
                        + " role='" + dev.dpp.role + "'") : "absent"));

            // Exercise the live readout paths too (diagnostics + system net config).
            s.refreshDiagnostics();
            dev.refreshNetworkConfig();

            s.scan();
            rootObj.scanTimer = Qt.createQmlObject(
                'import QtQuick; Timer { interval: 4500; running: true; repeat: false }', rootObj);
            rootObj.scanTimer.triggered.connect(function () {
                console.log("post-scan networks=" + s.networks.count() + " scanning=" + s.scanning
                            + " diag=" + Object.keys(s.diagnostics).length
                            + " ip=" + (dev.networkConfig.ipv4 || ""));
                // Read-only: never calls connectNetwork(), so the live link is untouched.
                console.log("busy=" + s.busy + " nmManaged=" + dev.managedByNetworkManager);
                Qt.quit();
            });
        });
    }
}
