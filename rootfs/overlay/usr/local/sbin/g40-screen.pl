#!/usr/bin/perl
# GlocalMe G40 screen power daemon (Android-like power key):
#   - short press of PM8941 pwrkey (/dev/input/event0, KEY_POWER) toggles screen off/on
#   - touch (/dev/input/event3) while screen is off wakes it
#   - idle timeout (default 120s, --idle N, 0 = disable) turns screen off
#   - screen off: sway dpms off + touch events disabled + backlight off
#   - screen on : sway dpms on + touch events enabled + backlight restored
#   - SIGUSR1 toggles (for testing), SIGTERM/SIGINT exits restoring screen on
#
# NOTE: we no longer use EVIOCGRAB on the touchscreen.  sway/libinput owns the
# evdev device, so EVIOCGRAB always returns EBUSY, and a stuck grab made touch
# dead after waking up.  Instead we ask sway to ignore touch input while the
# screen is off ("swaymsg input type:touch events disabled"), which works with
# the compositor instead of against it.
use strict; use warnings;
use Fcntl qw(O_RDONLY O_WRONLY O_NONBLOCK);
use IO::Select;
use IO::Handle;

my $FB_BLANK  = "/sys/class/graphics/fb0/blank";
my $BL_POWER  = "/sys/class/backlight/backlight/bl_power";
my $BL_BRIGHT = "/sys/class/backlight/backlight/brightness";
my $PWRKEY    = $ENV{G40_PWRKEY} || "/dev/input/event0";
my $TOUCH     = $ENV{G40_TOUCH}  || "/dev/input/event3";
my $RUNDIR    = "/run/user/0";

my $idle_timeout = 120;
for my $i (0 .. $#ARGV) {
    if ($ARGV[$i] eq "--idle" && defined $ARGV[$i+1]) { $idle_timeout = $ARGV[$i+1] + 0; }
}

my $logfh;
sub dbg {
    my ($m) = @_;
    unless ($logfh) {
        open($logfh, ">>", "/tmp/screen.log") or return;
    }
    print $logfh scalar(localtime) . " $m\n";
    $logfh->flush();
}

sub rdfile {
    my ($p) = @_;
    open(my $f, "<", $p) or return undef;
    my $v = <$f>;
    close $f;
    chomp $v if defined $v;
    return $v;
}
sub wrfile {
    my ($p, $v) = @_;
    open(my $f, ">", $p) or return 0;
    print $f "$v\n";
    close $f;
    return 1;
}

sub sway_sock {
    opendir(my $dh, $RUNDIR) or return undef;
    for my $n (readdir($dh)) {
        next unless $n =~ /^sway-ipc\.\d+\.\d+\.sock$/;
        my $s = "$RUNDIR/$n";
        closedir($dh);
        return (-S $s) ? $s : undef;
    }
    closedir($dh);
    return undef;
}
# Run swaymsg with the discovered socket; returns exit status (or -1 no sway)
sub sway_cmd {
    my (@args) = @_;
    my $sock = sway_sock();
    return -1 unless defined $sock;
    my $pid = fork();
    return -1 unless defined $pid;
    if ($pid == 0) {
        open(STDIN,  "<", "/dev/null");
        open(STDOUT, ">", "/dev/null");
        open(STDERR, ">", "/dev/null");
        $ENV{XDG_RUNTIME_DIR} = $RUNDIR;
        $ENV{SWAYSOCK} = $sock;
        exec("swaymsg", @args);
        exit 127;
    }
    waitpid($pid, 0);
    return $? >> 8;
}
sub sway_dpms {
    my ($onoff) = @_;
    my $r = sway_cmd("output", "DSI-1", "dpms", $onoff);
    dbg("sway_dpms($onoff): status=$r");
    return $r == 0;
}
sub touch_events {
    my ($on) = @_;
    my $r = sway_cmd("input", "type:touch", "events", $on ? "enabled" : "disabled");
    dbg("touch_events($on): status=$r");
    return $r == 0;
}

my $state = "on";
my $saved_bright = rdfile($BL_BRIGHT);
$saved_bright = 14 unless defined $saved_bright && $saved_bright =~ /^\d+$/ && $saved_bright > 0;

my %fh;
my %rev;
my $pwr_press_time;      # set while KEY_POWER is held down
my $pwr_acted = 0;       # long-press action already fired
my $LONG_PRESS = 5;      # seconds: hold KEY_POWER this long -> poweroff

sub screen_off {
    return if $state eq "off";
    dbg("screen_off");
    my $b = rdfile($BL_BRIGHT);
    $saved_bright = $b if defined $b && $b =~ /^\d+$/ && $b > 0;
    if (sway_sock()) {
        sway_dpms("off");
        touch_events(0);
    } else {
        wrfile($FB_BLANK, 4);
    }
    wrfile($BL_POWER, 4);
    wrfile($BL_BRIGHT, 0);
    $state = "off";
}
sub screen_on {
    return if $state eq "on";
    dbg("screen_on");
    if (sway_sock()) {
        sway_dpms("on");
        touch_events(1);
    } else {
        wrfile($FB_BLANK, 0);
    }
    wrfile($BL_POWER, 0);
    wrfile($BL_BRIGHT, $saved_bright);
    $state = "on";
}
sub toggle { if ($state eq "on") { screen_off(); } else { screen_on(); } }

my $toggle_req = 0;
$SIG{USR1} = sub { $toggle_req = 1; };
$SIG{TERM} = sub { screen_on(); exit 0; };
$SIG{INT}  = sub { screen_on(); exit 0; };

for my $dev ($PWRKEY, $TOUCH) {
    sysopen(my $fh, $dev, O_RDONLY | O_NONBLOCK) or next;
    $fh{$dev} = $fh;
    $rev{$fh} = $dev;
}
# Keep the power key away from systemd-logind, otherwise logind's default
# HandlePowerKey=poweroff turns a short press into a shutdown.  EVIOCGRAB on
# event0 works (sway only grabs the keyboard/touch, not pwrkey).
if ($fh{$PWRKEY}) {
    my $r = ioctl($fh{$PWRKEY}, 0x40044590, 1);
    dbg("grab_pwrkey rc=" . (defined $r ? $r : "undef") . " err=$!");
}
my $sel = IO::Select->new(values %fh);
my $last_activity = time();

while (1) {
    if ($toggle_req) { $toggle_req = 0; toggle(); $last_activity = time(); }
    my $timeout = 1;
    if ($idle_timeout > 0 && $state eq "on") {
        my $left = $idle_timeout - (time() - $last_activity);
        $timeout = $left > 0 ? ($left < 1 ? 1 : $left) : 0;
    }
    my @ready = $sel->can_read($timeout);
    for my $fh (@ready) {
        my $buf;
        my $n = sysread($fh, $buf, 24);
        next unless defined $n && $n == 24;
        my ($sec, $usec, $type, $code, $val) = unpack("q<q<S<S<i<", $buf);
        my $dev = $rev{$fh};
        if ($dev eq $PWRKEY) {
            if ($type == 1 && $code == 116 && $val == 1) {   # EV_KEY KEY_POWER down
                $pwr_press_time = time();
                $pwr_acted = 0;
                dbg("KEY_POWER down state=$state");
            } elsif ($type == 1 && $code == 116 && $val == 0) { # KEY_POWER up
                my $held = defined $pwr_press_time ? time() - $pwr_press_time : 0;
                $pwr_press_time = undef;
                if ($pwr_acted) {
                    dbg("KEY_POWER up after long-press ($held s), ignored");
                } else {
                    dbg("KEY_POWER up held=${held}s -> toggle");
                    toggle();
                    $last_activity = time();
                }
            }
        } elsif ($dev eq $TOUCH) {
            if ($state eq "off") {
                # first touch wakes the screen (touch events are still disabled
                # in sway, so this wake-up gesture does not click anything)
                if ($type == 3 && ($code == 0x35 || $code == 0x36 || $code == 0x30 || $code == 0x39)) {
                    screen_on();
                    $last_activity = time();
                }
            } else {
                $last_activity = time();
            }
        }
    }
    # long-press: holding KEY_POWER >= $LONG_PRESS seconds -> poweroff
    if (defined $pwr_press_time && !$pwr_acted && (time() - $pwr_press_time) >= $LONG_PRESS) {
        $pwr_acted = 1;
        dbg("KEY_POWER long-press " . (time() - $pwr_press_time) . "s -> poweroff");
        system("poweroff");
    }
    if ($idle_timeout > 0 && $state eq "on" && (time() - $last_activity) >= $idle_timeout) {
        screen_off();
    }
}
