// Starts and stops PlaybackService (lib/PlaybackService.java), an Android foreground service
// of the media playback type. While it runs Android treats the app as in use: it keeps its
// network and CPU with the screen locked, and shows an ongoing notification with the song.
//
// The app's AndroidManifest.xml has to declare the service, along with the FOREGROUND_SERVICE,
// FOREGROUND_SERVICE_MEDIA_PLAYBACK, WAKE_LOCK and POST_NOTIFICATIONS permissions.
const binding = require('./binding')

// Starts the service, or shows another song when it runs already. Android only lets an app
// start one while it's on screen, so this throws when called from the background with the
// service stopped
exports.start = function start(title = '', text = '') {
  binding.start(String(title), String(text))
}

exports.stop = function stop() {
  binding.stop()
}

// Asks for permission to show the notification, which Android 13 and later need. Returns
// whether it asked: false when the permission is there already, or not needed
exports.requestNotifications = function requestNotifications() {
  return binding.requestNotifications()
}
