## Hex Control
![](docs/img/HexCtrl_Main.jpg)

## Table of Contents
* [Introduction](#introduction)
* [How To Build](#how-to-build)
  * [Integrate Sources](#integrate-sources)
  * [Dynamic Link Library](#dynamic-link-library)
* [Creating](#creating)
  * [Classic Approach](#classic-approach)
  * [In Dialog](#in-dialog)
  * [CreateHexCtrl](#createhexctrl)
* [Setting Data](#setting-data)
* [Virtual Data Mode](#virtual-data-mode)
* [Virtual Bookmarks](#virtual-bookmarks)
* [Custom Colors](#custom-colors)
* [Themes](#themes)
* [Templates](#templates)
* [Documentation](#documentation)
* [Licensing](#licensing)

## [](#)Introduction
**HexCtrl** is the fully-featured Hex Control written in pure **Win32 API**.

### The main features of the **HexCtrl**:
* View and edit data up to **16EB** (exabyte)
* Two working modes: **Memory** and [**Virtual Data Mode**](#virtual-data-mode)
* Resizable virtual buffers with **Insert (`INS`) / Overwrite (`OVR`)** modes and full **Undo/Redo**
* Modified ("dirty") bytes tracking and highlighting
* Non-contiguous and rectangular block selection
* Auto-fit capacity to window width
* Custom base address and flat-to-virtual address mapping
* Customizable bottom **Info Bar**
* Fully-featured **Bookmarks Manager**
* Fully-featured **Search and Replace**
* Fully-featured **Data Interpreter**
* Grouping data with arbitrary group size
* Changeable codepage for the text area
* Many options to **Copy/Paste** to/from clipboard
* Modify data with **Filling** and many predefined **Operations** options
* Ability to visually divide data into [pages](docs/API.md#setpagesize)
* Print whole document/pages range/selection
* [Customizable colors for data](#custom-colors)
* [Powerful system of templates](#templates)
* [Assignable keyboard shortcuts via external config file](docs/API.md#setconfig)
* Customizable look and appearance, font, colors
* [Built-in **Dark Theme** and full custom theming support for control and its dialogs](#themes)
* **Per-Monitor V2 High-DPI Awareness** compliant
* Utilizes **AVX/AVX2** instruction set for best performance
* Supports compiling for the **ARM64** architecture
* Written with the **/std:c++20** standard conformance

## [](#)How To Build
`git clone https://github.com/jovibor/HexCtrl.git`

### [](#)Integrate Sources
To build **HexCtrl** from the sources:
1. Add all files from the `HexCtrl` folder into your project
1. Make sure to disable the **Precompiled Header** usage for all `*.ixx` files in the project
1. Add `#include "HexCtrl.h"`
1. Declare **HexCtrl** object: `auto m_myHex { HEXCTRL::CreateHexCtrl() };`
1. [Create](#creating) control instance

> [!NOTE]
> You can skip adding *dep/rapidjson-amalgam.h* into your project, to avoid polluting project's global namespace in the IDE.

### [](#)Dynamic Link Library
To build and use **HexCtrl** as a DLL:
1. Build **HexCtrl{x86/x64/ARM64}.dll** and **HexCtrl{x86/x64/ARM64}.lib** with the **HexCtrl DLL.vcxproj** project
1. Add `HexCtrl.h` header into your project
1. Tell to the linker a name of the **HexCtrl**'s `.lib` file.  
You can do it manually in your project settings, or with the help of this macro, which will expand and link to the appropriate `.lib` name based on current arch (`x86/x64/ARM64`) and build type (`Debug/Release`):
    ```cpp
    #ifdef _M_IX86
    #ifdef _DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlx86D"
    #else //^^^ _DEBUG / vvv !_DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlx86"
    #endif //^^^ !_DEBUG
    #elif defined(_M_X64) //^^^ _M_IX86 / vvv _M_X64
    #ifdef _DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlx64D"
    #else //^^^ _DEBUG / vvv !_DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlx64"
    #endif //^^^ !_DEBUG
    #elif defined(_M_ARM64) //^^^ _M_X64 / vvv _M_ARM64
    #ifdef _DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlARM64D"
    #else //^^^ _DEBUG / vvv !_DEBUG
    #define HEXCTRL_LIBNAME "HexCtrlARM64"
    #endif //^^^ _DEBUG
    #endif //^^^ _M_ARM64
    #pragma comment(lib, HEXCTRL_LIBNAME)
    ```

## [](#)Creating

### [](#)Classic Approach
First you need to create **HexCtrl** object:
```cpp
auto m_myHex { HEXCTRL::CreateHexCtrl() };
```
Then call the [`Create`](docs/API.md#create) method, which takes the [`HEXCREATE`](docs/API.md#hexcreate) struct with the all necessary information for the **HexCtrl** creation. 
The `HEXCREATE::dwStyle` and `dwExStyle` are [window](https://docs.microsoft.com/en-us/windows/win32/winmsg/window-styles) and [extended window](https://docs.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles) styles respectively, set these styles according to your needs. For all available options see the [`HEXCREATE`](docs/API.md#hexcreate) struct description.

### [](#)In Dialog
To use **HexCtrl** in a Dialog you can create it with the [Classic Approach](#classic-approach): call [`Create`](docs/API.md#create) method and provide all the necessary information.  
But there is another option:
1. Put the **Custom Control** from the **Toolbox** in **Visual Studio** dialog designer onto your dialog template.  
![](docs/img/HexCtrl_VSToolbox.jpg) ![](docs/img/HexCtrl_VSCustomCtrl.jpg)
1. In the **Properties** of this control in the **Class** field within the **Misc** section write: **HexCtrl_MainWnd**.
1. Declare `IHexCtrlPtr` member variable within your dialog class:
    ```cpp
    HEXCTRL::IHexCtrlPtr m_myHex { HEXCTRL::CreateHexCtrl() };
    ```
1. Call the [`CreateDialogCtrl`](docs/API.md#createdialogctrl) method from dialog's `OnInitDialog` method.
    ```cpp
    BOOL CMyDialog::OnInitDialog() {
        CDialogEx::OnInitDialog();
        m_myHex->CreateDialogCtrl(IDC_MY_HEX, m_hWnd);
        ...
        return TRUE;
    }
    ```

### [](#)CreateHexCtrl
```cpp 
[[nodiscard]] IHexCtrlPtr CreateHexCtrl();
```
This is the main factory function for creating **HexCtrl** object. The `IHexCtrlPtr` class is a `IHexCtrl` interface pointer wrapped into a standard `std::unique_ptr` with custom deleter, so you don't need to worry about its destruction.

## [](#)Setting Data
To set a data for the **HexCtrl** the [`SetData`](docs/API.md#setdata) method is used. The code below shows how to construct `HexCtrl` object and display first `0x1FF` bytes of the current app's memory:
```cpp
IHexCtrlPtr m_myHex { CreateHexCtrl() };

HEXCREATE hcs;
hcs.hWndParent = m_hWnd;
hcs.rect = {0, 0, 600, 400}; //Window rect.
m_myHex->Create(hcs);

HEXDATA hds;
hds.spnData = { reinterpret_cast<std::byte*>(GetModuleHandle(nullptr)), 0x1FF };
m_myHex->SetData(hds);
```
The next example shows how to display `std::string`'s text as hex data:
```cpp
std::string str = "My string";
HEXDATA hds;
hds.spnData = { reinterpret_cast<std::byte*>(str.data()), str.size() };
m_myHex->SetData(hds);
```

## [](#)Virtual Data Mode
Besides the standard mode, when the **HexCtrl** just holds a pointer to a data in a memory, it can also work in the **Virtual** mode. This mode can be useful in cases where you need to display a very large amount of a data that can't fit in the memory all at once.

If `HEXDATA::pHexVirtData` pointer is set, then the whole data routine will be done through it. This pointer is of [`IHexVirtData`](docs/API.md#ihexvirtdata) class type, which is a pure abstract base class.
You have to derive your own class from it and implement all its public methods.
Then provide a pointer to the created object of this derived class through the `HEXDATA::pHexVirtData` member, prior to call the [`SetData`](docs/API.md#setdata) method.

## [](#)Virtual Bookmarks
**HexCtrl** has innate functional to work with any amount of bookmarked regions. These regions can be assigned with individual background and text colors and description.

But if you have big and complicated data logic and want to handle all these bookmarks yourself, you can do it using the **Virtual Bookmarks** approach.  
In this mode all bookmarks' burden is handled by yourself by implementing the [`IHexVirtBookmarks`](docs/API.md#ihexvirtbookmarks) interface, and providing a pointer to this implementation to the **HexCtrl** by calling the [`IHexBookmarks::SetVirtualBkm`](docs/API.md#ihexbookmarkssetvirtualbkm) method.

## [](#)Custom Colors
If you'd like to colorize data regions with your own custom colors, use the [`IHexVirtColors`](docs/API.md#ihexvirtcolors) interface.  
You can assign a pointer to your implementation either through [`HEXDATA::pHexVirtColors`](docs/API.md#hexdata) when calling [`SetData`](docs/API.md#setdata), or dynamically at any time via [`SetVirtualColors`](docs/API.md#setvirtualcolors).

The `OnHexGetColor` method of this interface takes the control's `HWND` and the requested byte offset (`u64Offset`), and returns `std::optional<HEXCOLOR>`.  
Return `std::nullopt` to use the default control colors for the given offset, or return a [`HEXCOLOR`](docs/API.md#hexcolor) structure with custom `clrBk` and/or `clrText` values (setting either member to `CLR_INVALID` preserves the control's default background or text color while overriding the other).

## [](#)Themes
**HexCtrl** supports both a built-in dark theme and full custom theming for the main control and all internal dialogs.
* Call [`SetDarkTheme`](docs/API.md#setdarktheme) (or toggle it via the context menu / `CMD_APPEAR_DARKTHEME`) to switch between the default light and dark themes.
* Call [`SetColorTheme`](docs/API.md#setcolortheme) with a [`HEXTHEMECOLORS`](docs/API.md#hexthemecolors) struct to apply a completely custom color palette across the hex view, dialogs, lists, and buttons.

## [](#)Templates
![](docs/img/HexCtrl_Templates.jpg)  
**HexCtrl**'s templates is a powerful system for describing binary data structures using plain `.json` files. Templates can be loaded through the built-in **Template Manager** or programmatically via the [`IHexTemplates`](docs/API.md#ihextemplates) interface.  

See the **[Templates Guide](docs/Templates.md)** for the full JSON schema specification, supported data types, dynamic arrays, limits, and jumps.

## [](#)Documentation
* **[API Reference](docs/API.md)** — Complete reference for `IHexCtrl` methods, structures, virtual interfaces, enums, and `WM_NOTIFY` notification messages.
* **[Templates Guide](docs/Templates.md)** — JSON template syntax, custom types, dynamic arrays, and pointer jumps.

## [](#)Licensing
This software is available under **"The HexCtrl License"**, it is free for any **NON-COMMERCIAL** use.  
See the [LICENSE](https://github.com/jovibor/HexCtrl/blob/master/LICENSE) file.