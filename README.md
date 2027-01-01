# bare-playback-service

An Android foreground service that keeps a Bare app playing audio, and on the network, with the screen off.

Since Android 15 an app in the background loses its network about 20 seconds after the screen locks, unless it runs a foreground service. A music player that fetches the next song over the network then stops at the end of the current one. This module runs a service of the media playback type while music plays: Android keeps the app's network and, through a wake lock, its CPU, and shows an ongoing notification with the song.

```
npm i bare-playback-service
```

## Usage

```js
const playback = require('bare-playback-service')

// When playback starts, while the app is on screen
playback.start('Song title', 'Artist')
playback.requestNotifications()

// When the song changes
playback.start('Next song', 'Artist')

// When playback stops
playback.stop()
```

The app's manifest has to declare the service and its permissions. With `bare-build`, give it a template with `--android-manifest`, based on bare-build's own, with these lines added:

```xml
<uses-permission android:name="android.permission.FOREGROUND_SERVICE" />
<uses-permission android:name="android.permission.FOREGROUND_SERVICE_MEDIA_PLAYBACK" />
<uses-permission android:name="android.permission.WAKE_LOCK" />
<uses-permission android:name="android.permission.POST_NOTIFICATIONS" />

<!-- inside <application> -->
<service android:name="to.holepunch.bare.playback.PlaybackService" android:exported="false" android:foregroundServiceType="mediaPlayback" />
```

The notification takes the app's `@mipmap/ic_launcher_monochrome` as its icon when there is one.

## API

#### `playback.start([title][, text])`

Start the service, or show another song in its notification when it runs already. Android only lets an app start a foreground service while it is on screen, so this throws when called from the background with the service stopped. Once it runs, calls from the background are fine.

#### `playback.stop()`

Stop the service.

#### `const asked = playback.requestNotifications()`

Ask for permission to show the notification, which Android 13 and later need. The service runs either way. Returns whether it asked: `false` when the permission is there already, or isn't needed.

## Building

Needs the Android SDK, with platform 34, and the NDK:

```
npm i
npm run build
```

## License

Apache-2.0
