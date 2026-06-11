/*
 *  plasma-iwd — a Plasma 6 widget for iwd (iNet Wireless Daemon)
 *  Copyright 2026 and contributors
 *
 *  This program is free software: you can redistribute it and/or modify
 *  it under the terms of the GNU General Public License as published by
 *  the Free Software Foundation, either version 3 of the License, or
 *  (at your option) any later version.
 *
 *  Distributed in the hope that it will be useful, but WITHOUT ANY WARRANTY;
 *  without even the implied warranty of MERCHANTABILITY or FITNESS FOR A
 *  PARTICULAR PURPOSE.  See the GNU General Public License for more details.
 */

#pragma once

#include <QLatin1String>

// iwd lives on the *system* bus.
namespace Iwd {

inline constexpr char Service[] = "net.connman.iwd";

// Root object that implements org.freedesktop.DBus.ObjectManager.
inline constexpr char ObjectManagerPath[] = "/";
// AgentManager lives here.
inline constexpr char AgentManagerPath[] = "/net/connman/iwd";

// Object paths we export ourselves.
inline constexpr char AgentPath[] = "/io/github/iwd/agent";
inline constexpr char SignalAgentPath[] = "/io/github/iwd/signal_agent";

// Interfaces published by iwd.
inline constexpr char IfaceAdapter[]            = "net.connman.iwd.Adapter";
inline constexpr char IfaceDevice[]             = "net.connman.iwd.Device";
inline constexpr char IfaceStation[]            = "net.connman.iwd.Station";
inline constexpr char IfaceStationDiagnostic[]  = "net.connman.iwd.StationDiagnostic";
inline constexpr char IfaceAccessPoint[]        = "net.connman.iwd.AccessPoint";
inline constexpr char IfaceApDiagnostic[]       = "net.connman.iwd.AccessPointDiagnostic";
inline constexpr char IfaceAdHoc[]              = "net.connman.iwd.AdHoc";
inline constexpr char IfaceDpp[]                = "net.connman.iwd.DeviceProvisioning";
inline constexpr char IfaceWps[]                = "net.connman.iwd.SimpleConfiguration";
inline constexpr char IfaceNetwork[]            = "net.connman.iwd.Network";
inline constexpr char IfaceKnownNetwork[]       = "net.connman.iwd.KnownNetwork";
inline constexpr char IfaceAgentManager[]       = "net.connman.iwd.AgentManager";
inline constexpr char IfaceAgent[]              = "net.connman.iwd.Agent";
inline constexpr char IfaceSignalLevelAgent[]   = "net.connman.iwd.SignalLevelAgent";

// Standard freedesktop interfaces.
inline constexpr char IfaceObjectManager[]      = "org.freedesktop.DBus.ObjectManager";
inline constexpr char IfaceProperties[]         = "org.freedesktop.DBus.Properties";

// The one error name iwd treats specially when an agent request is dismissed.
inline constexpr char ErrorCanceled[]           = "net.connman.iwd.Agent.Error.Canceled";

// Signal-strength thresholds in dBm, strongest first. These are handed to iwd's
// RegisterSignalLevelAgent and also used to bucket GetOrderedNetworks values.
// Index 0 == "excellent", index 4 == "none".
inline constexpr short SignalThresholds[] = {-60, -67, -74, -81};
inline constexpr int SignalLevels = 5; // thresholds + 1

} // namespace Iwd
