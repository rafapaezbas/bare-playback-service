package to.holepunch.bare.playback;

import android.app.Notification;
import android.app.NotificationChannel;
import android.app.NotificationManager;
import android.app.PendingIntent;
import android.app.Service;
import android.content.Intent;
import android.content.pm.ServiceInfo;
import android.os.Build;
import android.os.IBinder;
import android.os.PowerManager;

// Keeps the app in the foreground in Android's eyes while music plays. Since Android 15 an app
// in the background has its network cut off, so a song that has yet to be fetched from a peer
// never arrives once the screen is locked. A foreground service of the media playback type is
// how Android lets a player keep going: it shows an ongoing notification, and the app keeps
// its network and, with the wake lock, the CPU between songs.
public class PlaybackService extends Service {
  public static final String EXTRA_TITLE = "title";
  public static final String EXTRA_TEXT = "text";

  private static final String CHANNEL = "playback";
  private static final int NOTIFICATION = 1;

  private PowerManager.WakeLock wakeLock;

  @Override
  public int onStartCommand(Intent intent, int flags, int startId) {
    String title = intent == null ? null : intent.getStringExtra(EXTRA_TITLE);
    String text = intent == null ? null : intent.getStringExtra(EXTRA_TEXT);

    Notification notification = notification(title, text);

    // Every start shows the latest song, and must call startForeground again, or Android stops
    // the app for having promised a foreground service it didn't start
    if (Build.VERSION.SDK_INT >= 29) {
      startForeground(NOTIFICATION, notification, ServiceInfo.FOREGROUND_SERVICE_TYPE_MEDIA_PLAYBACK);
    } else {
      startForeground(NOTIFICATION, notification);
    }

    if (wakeLock == null) {
      PowerManager power = (PowerManager) getSystemService(POWER_SERVICE);
      wakeLock = power.newWakeLock(PowerManager.PARTIAL_WAKE_LOCK, getPackageName() + ":playback");
      wakeLock.setReferenceCounted(false);
      wakeLock.acquire();
    }

    // Android restarting a killed service has no song to show and no app to play it
    return START_NOT_STICKY;
  }

  @Override
  public void onDestroy() {
    if (wakeLock != null) {
      wakeLock.release();
      wakeLock = null;
    }
    super.onDestroy();
  }

  @Override
  public IBinder onBind(Intent intent) {
    return null;
  }

  private Notification notification(String title, String text) {
    NotificationManager manager = (NotificationManager) getSystemService(NOTIFICATION_SERVICE);

    if (manager.getNotificationChannel(CHANNEL) == null) {
      // Low importance: no sound or pop-up, it just sits in the shade and on the lock screen
      NotificationChannel channel = new NotificationChannel(CHANNEL, "Playback", NotificationManager.IMPORTANCE_LOW);
      channel.setShowBadge(false);
      manager.createNotificationChannel(channel);
    }

    Notification.Builder builder = new Notification.Builder(this, CHANNEL)
      .setSmallIcon(smallIcon())
      .setContentTitle(title)
      .setContentText(text)
      .setOngoing(true)
      .setShowWhen(false)
      .setCategory(Notification.CATEGORY_TRANSPORT)
      .setVisibility(Notification.VISIBILITY_PUBLIC);

    // Tapping the notification goes back to the app
    Intent launch = getPackageManager().getLaunchIntentForPackage(getPackageName());
    if (launch != null) {
      builder.setContentIntent(PendingIntent.getActivity(this, 0, launch, PendingIntent.FLAG_IMMUTABLE));
    }

    if (Build.VERSION.SDK_INT >= 31) {
      builder.setForegroundServiceBehavior(Notification.FOREGROUND_SERVICE_IMMEDIATE);
    }

    return builder.build();
  }

  // The status bar draws a small icon as a silhouette, so it takes the app's monochrome icon
  // when it has one. The launcher icon would show as a plain square
  private int smallIcon() {
    int icon = getResources().getIdentifier("ic_launcher_monochrome", "mipmap", getPackageName());
    if (icon != 0) return icon;
    return android.R.drawable.ic_media_play;
  }
}
