# Nano Launcher Frontend

Vue 3 frontend for the Nano Launcher application.

## Setup

```bash
npm install
```

## Development

```bash
npm run dev
```

## Build

```bash
npm run build
```

This will build the application to `../resources/assets/` for integration with the Qt application.

## Important Notes

### qwebchannel.js

The `public/qwebchannel.js` file is currently a placeholder. Before building for production, you need to:

1. Obtain the actual `qwebchannel.js` from one of these sources:
   - Your Qt installation: `C:/Qt/5.15.2/msvc2019_64/lib/cmake/Qt5WebChannel/qwebchannel.js`
   - Qt GitHub: https://github.com/qt/qtwebchannel/blob/5.15/src/webchannel/qwebchannel.js
   - Alternative: https://gist.github.com/gencer/c8a1ba785a68faf37d99069c4bd21f47

2. Replace `public/qwebchannel.js` with the actual file

### Build Output

The build is configured to output to `../resources/assets/` with predictable filenames:
- JavaScript: `js/[name].js`
- CSS: `css/[name].css`

This ensures compatibility with Qt's QRC resource system.

## Project Structure

```
frontend/
├── package.json           # Dependencies and scripts
├── vite.config.js         # Vite configuration
├── index.html             # HTML template
├── src/
│   ├── main.js            # Application entry point
│   ├── App.vue            # Main component
│   └── services/
│       └── bridge.js      # QWebChannel bridge (placeholder)
└── public/
    └── qwebchannel.js     # Qt WebChannel library (needs replacement)
```

## Next Steps

- Task 5: Implement the actual launcher UI components
- Task 6: Implement the QWebChannel bridge in `services/bridge.js`
