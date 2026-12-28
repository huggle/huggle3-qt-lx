# Huggle 3 AI Development Guide

Huggle 3 is a C++/Qt-based anti-vandalism tool for Wikipedia and MediaWiki sites. This guide helps AI coding agents understand the project's unique architecture and patterns.

## Project Architecture

### Core Module Structure
- **huggle_core**: Core logic, MediaWiki API handling, extension system
- **huggle_ui**: Qt-based UI components, web engine integration  
- **huggle**: Main executable that combines core + UI
- **huggle_res**: Shared resources (images, stylesheets)
- **huggle_l10n**: Localization/translation files

### Key Classes and Patterns
- `WikiEdit`: Central entity representing page changes with 3-stage lifecycle (`StatusNone` → `StatusPreProcessed` → `StatusProcessed`)
- `Core::HuggleCore`: Global singleton controlling GC, extensions, configuration
- `QueryPool` (HGQP): Manages asynchronous MediaWiki API calls
- `Collectable`: Base class of reference counted objects managed by custom garbage collector, for example `WikiEdit`, `Query` (and all queries derived from it), `Message` and `HistoryItem`. Other classes, such as `WikiPage`, `WikiUser` or `WikiSite`, are not collectable and have a regular owner
- `Collectable_SmartPtr<T>` (`collectable_smartptr.hpp`): Holds a reference to a collectable object, use it instead of raw pointers

### Extension System
Extensions are shared libraries loaded into the Huggle process, they communicate with it using hooks:
```cpp
// Extension hooks are called through Hooks namespace
Hooks::EditAfterPreProcess(edit);  // Calls all registered extensions + scripts

// Extensions implement iExtension interface
class MyExtension : public QObject, public Huggle::iExtension {
    void Hook_EditPreProcess(void *edit) override;
};
```

## Build System & Development Workflow

### Essential Build Commands
```bash
# Configure (enable extensions + web engine)
./configure --extension --web-engine

# Build in release directory
cd release && make

# Build with Qt6 instead of Qt5
./configure --qt6 --extension
```

### CMake Options (set via configure script)
- `HUGGLE_EXT=TRUE`: Build extensions
- `WEB_ENGINE=true`: Use Chromium instead of WebKit
- `QT6_BUILD=true`: Target Qt6 (forces WebEngine)
- `CMAKE_BUILD_TYPE=Debug/Release`: Debug vs release builds

### Project-Specific Conventions

#### Memory Management
- Use `Collectable_SmartPtr<T>` for shared references to collectable objects
- Never `delete` a collectable object that something else may be using, release your reference (`DecRef()`, `UnregisterConsumer()`) and let the GC delete it
- Lists of raw pointers to objects that are not collectable can be deleted with `HUGGLE_CLEAR_PQ_LIST()` macro

#### Logging & Debugging  
```cpp
HUGGLE_LOG("Info message");
HUGGLE_WARNING("Warning text");
HUGGLE_ERROR("Error occurred");
HUGGLE_DEBUG("Debug info", verbosity_level);
```

#### Localization System
Huggle uses XML-based localization files stored in `src/huggle_l10n/Localization/` (`src/Localization` is just a symlink to it):
```cpp
// Use _l() function for all user-facing strings
UiGeneric::pMessageBox(this, _l("error"), _l("no-projects-defined-in-list"));

// With parameters (use $1, $2, etc. in XML)
UiGeneric::pMessageBox(this, _l("error"), _l("block-fail", reason), MessageBoxStyleError);
```

**Adding new localizations:**
1. Add string to `src/huggle_l10n/Localization/en.xml`, and its description for translators to `qqq.xml` in the same folder. Don't edit other languages, they are updated from translatewiki.net:
   ```xml
   <string name="main-new-message">Your message here with $1 parameter</string>
   ```
2. Use in code with `_l("main-new-message")` or `_l("main-new-message", param1, param2)`
3. Never hardcode user-facing strings; always use localization keys

#### Configuration Access
```cpp
// Global config via hcfg singleton
hcfg->GetExtensionConfig("extension_name", "key", "default");

// Platform-specific paths
HUGGLE_GLOBAL_EXTENSION_PATH  // Platform-dependent extension directory
```

#### Qt Version Compatibility
Code must support both Qt5 and Qt6:
```c
#ifdef QT6_BUILD
    #define HMUTEX_TYPE QRecursiveMutex
    #define HREGEX_TYPE QRegularExpression
#else
    #define HMUTEX_TYPE QMutex
    #define HREGEX_TYPE QRegExp
#endif
```

### Hook System for Extensions & Scripts
Hook IDs are defined in `script.hpp`:
- `HUGGLE_SCRIPT_HOOK_EDIT_BEFORE_PRE_PROCESS` (`edit_before_pre_process`) - Before edit is pre-processed, return false to ignore the edit
- `HUGGLE_SCRIPT_HOOK_EDIT_PRE_PROCESS` (`edit_after_pre_process`) - After edit is pre-processed
- `HUGGLE_SCRIPT_HOOK_EDIT_POST_PROCESS` (`edit_post_process`) - After edit is post-processed
- `HUGGLE_SCRIPT_HOOK_EDIT_ON_REVERT` (`edit_on_revert`) - When edit is reverted

Names used by scripts are translated to these IDs in `Script::GetHookID()`.

JavaScript extensions register hooks:
```javascript
huggle.register_hook("edit_after_pre_process", "myFunction");
```

### MediaWiki Integration Patterns
- All API calls go through `ApiQuery` class and `QueryPool`
- Use `MediaWiki::FromMWTimestamp()` / `ToMWTimestamp()` for time conversion
- Edit objects track MediaWiki revision IDs (`revid_ht` type)
- Namespace handling uses `MEDIAWIKI_DEFAULT_NS_*` constants

### Thread Safety Notes
- `WikiEdit_ProcessorThread` calculates score of edits asynchronously, this is the last step of their post-processing
- Use `HMUTEX_TYPE` locks for thread-safe operations
- Extensions and scripts run in the main thread, they have no thread of their own. The only exception is `Hook_EditBeforeScore`, which is called from `WikiEdit_ProcessorThread`, so it must not touch UI or anything else that is not thread safe
- Garbage collector runs only in the main thread

When modifying core logic, always consider the extension hook points and ensure backward compatibility with the plugin architecture.