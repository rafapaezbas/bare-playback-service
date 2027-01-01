/**
 * Start the playback service, or show another song in its notification when it runs already.
 * Android only lets an app start one while it's on screen.
 * @throws When Android refuses to start the service.
 */
export function start(title?: string, text?: string): void

/** Stop the playback service. */
export function stop(): void

/**
 * Ask for permission to show the notification, which Android 13 and later need.
 * @returns Whether it asked: false when the permission is there already, or isn't needed.
 */
export function requestNotifications(): boolean
