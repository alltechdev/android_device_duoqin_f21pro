# F21 built-in camera provider

The device and session implementation, utilities, conversion helpers and
Soong dependencies derive from AOSP through LineageOS hardware/interfaces
[device/default at a0221f11248a924532444fc7de85d41998b9fe1e](https://github.com/LineageOS/android_hardware_interfaces/tree/a0221f11248a924532444fc7de85d41998b9fe1e/camera/device/default).
The original copyright notices and Apache 2.0 license remain here.
The F21 provider entry point, identification logic and packed Bayer converter
are new Apache 2.0 source. This copy builds only into the F21 vendor binary.
The upstream USB provider remains independent.

The provider identifies the two built-in sensors through V4L2 QUERYCAP.
Camera IDs and orientation follow the stock F21 Camera2 configuration.
Each request starts a fresh capture and stops the sensor before returning
its frame. The driver timestamps the first observed drain. A Bayer sample
grid guides shutter and gain for the next frame.

The provider reports LIMITED metadata, but capture can fall below one
frame per second. It omits the required AE frame rate ranges. Clients
that require them can fail. White balance is fixed and focus triggers do
not report a lock.
