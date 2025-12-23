/**
 * QWebChannel bridge service
 * Connects Vue.js frontend to Qt C++ backend via UiBridge
 */

// Store callbacks
let stateCallback = null;
let progressCallback = null;
let exitCallback = null;

// UI object from Qt
let ui = null;

// Initialize when DOM is ready
function initialize() {
  if (typeof QWebChannel === 'undefined') {
    console.warn('QWebChannel not available - running in standalone mode');
    return;
  }

  // qt.webChannelTransport is provided by Qt WebEngine
  new QWebChannel(qt.webChannelTransport, (channel) => {
    ui = channel.objects.ui;

    if (!ui) {
      console.error('UiBridge not found in QWebChannel');
      return;
    }

    // Connect to signals
    ui.stateChanged.connect((state) => {
      if (stateCallback) {
        stateCallback(state);
      }
    });

    ui.updateProgress.connect((file, percent, speed) => {
      if (progressCallback) {
        progressCallback({ file, percent, speed });
      }
    });

    ui.gameExited.connect((exitCode) => {
      if (exitCallback) {
        exitCallback(exitCode);
      }
    });

    console.log('QWebChannel bridge initialized');
  });
}

// Auto-initialize
if (document.readyState === 'loading') {
  document.addEventListener('DOMContentLoaded', initialize);
} else {
  initialize();
}

export default {
  onStateChanged(callback) {
    stateCallback = callback;
  },

  onUpdateProgress(callback) {
    progressCallback = callback;
  },

  onGameExited(callback) {
    exitCallback = callback;
  },

  requestLaunch() {
    if (ui) {
      ui.requestLaunch();
    } else {
      console.warn('Cannot launch - QWebChannel not connected');
    }
  },

  requestRestart() {
    if (ui) {
      ui.requestRestart();
    } else {
      console.warn('Cannot restart - QWebChannel not connected');
    }
  },

  // Window control methods
  minimizeWindow() {
    if (ui) {
      ui.minimizeWindow();
    }
  },

  closeWindow() {
    if (ui) {
      ui.closeWindow();
    }
  },

  startWindowDrag() {
    if (ui) {
      ui.startWindowDrag();
    }
  }
};
