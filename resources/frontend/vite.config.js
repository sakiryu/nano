import { defineConfig } from 'vite'
import vue from '@vitejs/plugin-vue'
import { resolve } from 'path'

export default defineConfig({
  plugins: [vue()],
  base: './',
  build: {
    outDir: resolve(__dirname, '../resources/assets'),
    emptyOutDir: true,
    rollupOptions: {
      output: {
        // Use predictable filenames for easier QRC integration
        entryFileNames: 'js/[name].js',
        chunkFileNames: 'js/[name].js',
        assetFileNames: (assetInfo) => {
          if (assetInfo.name.endsWith('.css')) {
            return 'css/[name].[ext]'
          }
          return 'assets/[name].[ext]'
        }
      }
    },
    // Disable CSS code splitting to have a single CSS file
    cssCodeSplit: false
  }
})
