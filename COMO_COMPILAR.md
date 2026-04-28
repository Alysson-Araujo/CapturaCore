# 🛠️ How to Install Visual Studio and Build

## ✅ What you already have:
- ✅ Qt 6.7.3 installed
- ✅ CMake installed
- ❌ **Visual Studio 2022** (not installed yet)

---

## 🚀 Option 1: Build Tools (RECOMMENDED - Fastest)

### Download (200 MB initially, then downloads the components)
**Direct link**: https://aka.ms/vs/17/release/vs_BuildTools.exe

### Installation (5 minutes + 15 min download):

1. Run `vs_BuildTools.exe`
2. Check: **"Desktop development with C++"**
3. Click **Install**
4. Wait for it to finish (~4-6 GB total)

### After installation:
```cmd
cd "C:\Users\alyss\OneDrive\Documentos\projeto separado\software_captura_consoles_v2"
build.bat
```

✅ The main build script will configure and compile the project.

---

## 🎨 Option 2: Visual Studio Community (Full IDE)

If you want the IDE with visual editor and graphical debugger:

### Download
**Link**: https://visualstudio.microsoft.com/pt-br/downloads/

### Installation (same steps):
1. Download "Visual Studio Community 2022"
2. Check: **"Desktop development with C++"**
3. Install (~8-10 GB)

### After installation:
```cmd
cd "C:\Users\alyss\OneDrive\Documentos\projeto separado\software_captura_consoles_v2"
build.bat
```

---

## 🎯 Alternative Method (Manual)

If the script doesn't work automatically:

1. **Search in the Start Menu**:
   - "Developer Command Prompt for VS 2022" or
   - "x64 Native Tools Command Prompt for VS 2022"

2. **In the prompt that opens**, navigate to the folder:
   ```cmd
   cd "C:\Users\alyss\OneDrive\Documentos\projeto separado\software_captura_consoles_v2"
   ```

3. **Execute**:
   ```cmd
   build.bat
   ```

---

## 📋 Process Summary

```
1. Download `vs_BuildTools.exe` (or VS Community)
   ↓
2. Install it (check "Desktop development with C++")
   ↓
3. Run `build.bat`
   ↓
4. 🎉 Application built!
```

---

## ⏱️ Estimated Total Time

- **Download**: 5-10 minutes (depends on your connection)
- **Installation**: 15-20 minutes
- **Compilation**: 3-5 minutes
- **TOTAL**: ~25-35 minutes

---

## 🆘 If there is an error

1. Make sure you check "Desktop development with C++" when installing
2. Try running it from inside the "Developer Command Prompt"
3. View detailed error logs
4. Consult this same file for complete troubleshooting

---

## 📞 Questions?

The scripts will guide you! If there is an error, they show clear messages of what to do.

**Relevant files**:
- `build.bat` - Main compilation script
- `compile.bat` - Alternative for environments with Build Tools
