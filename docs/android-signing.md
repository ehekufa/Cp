# Android release signing

The Actions workflow always builds a debug APK as a recovery artifact. Android Gradle signs this with the runner's debug key; because hosted runners are ephemeral, that signature is **not stable** and is not suitable for installing updates over older builds.

For repeatable release updates, the repository must have one private PKCS#12 upload keystore stored only as GitHub Actions secrets. Never commit the `.p12` file or passwords to this public repository.

Configure these repository Actions secrets:

- `ANDROID_SIGNING_KEYSTORE_BASE64`: base64-encoded PKCS#12 keystore.
- `ANDROID_KEYSTORE_PASSWORD`: keystore password.
- `ANDROID_KEY_ALIAS`: key alias inside the keystore.
- `ANDROID_KEY_PASSWORD`: private-key password.

When all four secrets are present, `builds.yml` produces `app-release.apk` and uploads it as `cph26ny-android-release-apk`. Without them, CI uploads only the debug fallback and emits a warning. Keep a secure backup of the original keystore: losing it means future APKs cannot update installations signed with that certificate.

APK byte size is not a source-code line-count measure. Release builds should contain working functionality, not padded or generated dead code. Keep `.cp` examples and libraries meaningful and testable.
