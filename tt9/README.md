# Traditional T9

[sspanak and the Traditional T9 contributors](https://github.com/sspanak/tt9/tree/06b127ed31d97370ccb5733039cdc67505dc8b5a)
provide the keyboard under [Apache 2.0](https://github.com/sspanak/tt9/blob/06b127ed31d97370ccb5733039cdc67505dc8b5a/LICENSE.txt).
The [DumberOS integration by Michal Brzozowski](https://github.com/DumberOS/device_phh_treble/commit/e0bf2b25ec9acf380cfe15f65c994c54a84c3f18)
inspired preinstallation on the F21.

Run `python3 device/duoqin/f21pro/tt9/build.py` before the ROM build.
It uses the Lineage JDK, Android SDK 37 and upstream Gradle wrapper to
build Lite from pinned source. The product signs it as a normal app.
Upstream-signed APKs cannot update this build in place. Predictive
dictionaries download separately and retain their own licenses.
