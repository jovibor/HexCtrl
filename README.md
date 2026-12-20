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
* [Templates](#templates)
* [Methods](#methods) <details><summary>_Expand_</summary>
  * [ClearData](#cleardata)
  * [Create](#create)
  * [CreateDialogCtrl](#createdialogctrl)
  * [Delete](#delete)
  * [DeleteData](#deletedata)
  * [DestroyWindow](#destroywindow)
  * [ExecuteCmd](#executecmd)
  * [GetActualWidth](#getactualwidth)
  * [GetBaseAddress](#getbaseaddress)
  * [GetBookmarks](#getbookmarks)
  * [GetCacheSize](#getcachesize)
  * [GetCapacity](#getcapacity)
  * [GetCaretPos](#getcaretpos)
  * [GetCharsExtraSpace](#getcharsextraspace)
  * [GetCodepage](#getcodepage)
  * [GetColors](#getcolors)
  * [GetData](#getdata)
  * [GetDataSize](#getdatasize)
  * [GetDateInfo](#getdateinfo)
  * [GetDlgItemHandle](#getdlgitemhandle)
  * [GetFont](#getfont)
  * [GetGroupSize](#getgroupsize)
  * [GetHWND](#gethwnd) 
  * [GetMenuHandle](#getmenuhandle)
  * [GetPagesCount](#getpagescount)
  * [GetPagePos](#getpagepos)
  * [GetPageSize](#getpagesize)
  * [GetScrollRatio](#getscrollratio)
  * [GetSelection](#getselection)
  * [GetTemplates](#gettemplates)
  * [GetUnprintableChar](#getunprintablechar)
  * [GetWndHandle](#getwndhandle)
  * [GoToOffset](#gotooffset)
  * [HasSelection](#hasselection)
  * [HitTest](#hittest)
  * [InsertData](#insertdata)
  * [IsAutoFitCapacity](#isautofitcapacity)
  * [IsCmdAvail](#iscmdavail)
  * [IsCreated](#iscreated)
  * [IsDataSet](#isdataset)
  * [IsHexCharsUpper](#ishexcharsupper)
  * [IsInfoBarShown](#isinfobarshown)
  * [IsInsertMode](#isinsertmode)
  * [IsMutable](#ismutable)
  * [IsOffsetAsHex](#isoffsetashex)
  * [IsOffsetVisible](#isoffsetvisible)
  * [IsResizable](#isresizable)
  * [IsVirtual](#isvirtual)
  * [MapFlatToVirtual](#mapflattovirtual)
  * [MapVirtualToFlat](#mapvirtualtoflat)
  * [ModifyData](#modifydata)
  * [PreTranslateMsg](#pretranslatemsg)
  * [Redraw](#redraw)
  * [SetAutoFitCapacity](#setautofitcapacity)
  * [SetBaseAddress](#setbaseaddress)
  * [SetCacheSize](#setcachesize)
  * [SetCapacity](#setcapacity)
  * [SetCaretPos](#setcaretpos)
  * [SetCharsExtraSpace](#setcharsextraspace)
  * [SetCodepage](#setcodepage)
  * [SetColors](#setcolors)
  * [SetConfig](#setconfig)
  * [SetData](#setdata)
  * [SetDateInfo](#setdateinfo)
  * [SetDlgProperties](#setdlgproperties)
  * [SetFont](#setfont)
  * [SetGroupSize](#setgroupsize)
  * [SetHexCharsUpper](#sethexcharsupper)
  * [SetInsertMode](#setinsertmode)
  * [SetMenuItem](#setmenuitem)
  * [SetMutable](#setmutable)
  * [SetOffsetAsHex](#setoffsetashex)
  * [SetPageSize](#setpagesize)
  * [SetRedraw](#setredraw)
  * [SetResizable](#setresizable)
  * [SetScrollRatio](#setscrollratio)
  * [SetSelection](#setselection)
  * [SetUnprintableChar](#setunprintablechar)
  * [SetVirtualColors](#setvirtualcolors)
  * [SetVirtualData](#setvirtualdata)
  * [SetWindowPos](#setwindowpos)
  * [ShowInfoBar](#showinfobar)
   </details>
* [Structures](#structures) <details><summary>_Expand_</summary>
  * [HEXBKM](#hexbkm)
  * [HEXBKMINFO](#hexbkminfo)
  * [HEXCOLOR](#hexcolor)
  * [HEXCOLORS](#hexcolors)
  * [HEXCREATE](#hexcreate)
  * [HEXDATA](#hexdata)
  * [HEXHITTEST](#hexhittest)
  * [HEXINFOBAR](#hexinfobar)
  * [HEXMENUINFO](#hexmenuinfo)
  * [HEXMODIFY](#hexmodify)
  * [HEXSPAN](#hexspan)
  * [HEXTEMPLATEAPPLIED](#hextemplateapplied)
  * [HEXTEMPLATELIMIT](#hextemplatelimit)
  * [HEXVISION](#hexvision)
  </details>
* [Interfaces](#interfaces) <details><summary>_Expand_</summary>
  * [IHexBookmarks](#ihexbookmarks)
  * [IHexTemplates](#ihextemplates)
  * [IHexVirtBookmarks](#ihexvirtbookmarks)
  * [IHexVirtColors](#ihexvirtcolors)
  * [IHexVirtData](#ihexvirtdata)
  </details>
* [Enums](#enums) <details><summary>_Expand_</summary>
  * [EHexCmd](#ehexcmd)
  * [EHexDataType](#ehexdatatype)
  * [EHexDlgItem](#ehexdlgitem)
  * [EHexMenuItem](#ehexmenuitem)
  * [EHexModifyMode](#ehexmodifymode)
  * [EHexOperMode](#ehexopermode)
  * [EHexWnd](#ehexwnd)
   </details>
* [Notification Messages](#notification-messages) <details><summary>_Expand_</summary>
  * [HEXCTRL_MSG_BKMCLICK](#hexctrl_msg_bkmclick) 
  * [HEXCTRL_MSG_CONTEXTMENU](#hexctrl_msg_contextmenu)
  * [HEXCTRL_MSG_DESTROY](#hexctrl_msg_destroy)
  * [HEXCTRL_MSG_DLGBKMMGR](#hexctrl_msg_dlgbkmmgr)
  * [HEXCTRL_MSG_DLGCODEPAGE](#hexctrl_msg_dlgcodepage)
  * [HEXCTRL_MSG_DLGDATAINTERP](#hexctrl_msg_dlgdatainterp)
  * [HEXCTRL_MSG_DLGGOTO](#hexctrl_msg_dlggoto)
  * [HEXCTRL_MSG_DLGMODIFY](#hexctrl_msg_dlgmodify)
  * [HEXCTRL_MSG_DLGSEARCH](#hexctrl_msg_dlgsearch)
  * [HEXCTRL_MSG_DLGTEMPLMGR](#hexctrl_msg_dlgtemplmgr)
  * [HEXCTRL_MSG_MENUCLICK](#hexctrl_msg_menuclick)
  * [HEXCTRL_MSG_SETCAPACITY](#hexctrl_msg_setcapacity)
  * [HEXCTRL_MSG_SETCARET](#hexctrl_msg_setcaret)
  * [HEXCTRL_MSG_SETCODEPAGE](#hexctrl_msg_setcodepage)
  * [HEXCTRL_MSG_SETDATA](#hexctrl_msg_setdata)
  * [HEXCTRL_MSG_SETDATASIZE](#hexctrl_msg_setdatasize)
  * [HEXCTRL_MSG_SETFONT](#hexctrl_msg_setfont)
  * [HEXCTRL_MSG_SETGROUPSIZE](#hexctrl_msg_setgroupsize)
  * [HEXCTRL_MSG_SETOFFSETMODE](#hexctrl_msg_setoffsetmode)
  * [HEXCTRL_MSG_SETSELECTION](#hexctrl_msg_setselection)
  * [HEXCTRL_MSG_TEMPL_LIMIT](#hexctrl_msg_templ_limit)
   </details>
* [Licensing](#licensing)

## [](#)Introduction
**HexCtrl** is the fully-featured Hex Control written in pure **Win32 API**.

### The main features of the **HexCtrl**:
* View and edit data up to **16EB** (exabyte)
* Two working modes: **Memory** and [**Virtual Data Mode**](#virtual-data-mode)
* Resizable virtual buffers with **Insert (`INS`) / Overwrite (`OVR`)** modes and full **Undo/Redo**
* Fully-featured **Bookmarks Manager**
* Fully-featured **Search and Replace**
* Fully-featured **Data Interpreter**
* Grouping data with arbitrary group size
* Changeable codepage for the text area
* Many options to **Copy/Paste** to/from clipboard
* Modify data with **Filling** and many predefined **Operations** options
* **Undo/Redo**
* Ability to visually divide data into [pages](#setpagesize)
* Print whole document/pages range/selection
* Customizable colors for data with [**Custom Colors**](#custom-colors)
* Powerful system of [Templates](#templates)
* [Assignable keyboard shortcuts](#setconfig) via external config file
* Customizable look and appearance, font, colors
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
1. Build **HexCtrl{x86/x64/ARM64}.dll** and **HexCtrl{x86/x64/ARM64}.lib** with the **HexCtrl DLL.vcxproj**  project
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
Then call the [`Create`](#create) method, which takes the [`HEXCREATE`](#hexcreate) struct with the all necessary information for the **HexCtrl** creation. The `HEXCREATE::dwStyle` and `dwExStyle` are [window](https://docs.microsoft.com/en-us/windows/win32/winmsg/window-styles) and [extended window](https://docs.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles) styles respectively, set these styles according to your needs. For all available options see the [`HEXCREATE`](#hexcreate) struct description.

### [](#)In Dialog
To use **HexCtrl** in a Dialog you can create it with the [Classic Approach](#classic-approach): call [`Create`](#create) method and provide all the necessary information.  
But there is another option:
1. Put the **Custom Control** from the **Toolbox** in **Visual Studio** dialog designer onto your dialog template.  
![](docs/img/HexCtrl_VSToolbox.jpg) ![](docs/img/HexCtrl_VSCustomCtrl.jpg)
1. In the **Properties** of this control in the **Class** field within the **Misc** section write: **HexCtrl_MainWnd**.
1. Declare `IHexCtrlPtr` member variable within your dialog class:
    ```cpp
    HEXCTRL::IHexCtrlPtr m_myHex { HEXCTRL::CreateHexCtrl() };
    ```
1. Call the [`CreateDialogCtrl`](#createdialogctrl ) method from dialog's `OnInitDialog` method.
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
To set a data for the **HexCtrl** the [`SetData`](#setdata) method is used. The code below shows how to construct `HexCtrl` object and display first `0x1FF` bytes of the current app's memory:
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

If `HEXDATA::pHexVirtData` pointer is set, then the whole data routine will be done through it. This pointer is of [`IHexVirtData`](#ihexvirtdata) class type, which is a pure abstract base class.
You have to derive your own class from it and implement all its public methods.
Then provide a pointer to the created object of this derived class through the `HEXDATA::pHexVirtData` member, prior to call the [`SetData`](#setdata) method.

## [](#)Virtual Bookmarks
**HexCtrl** has innate functional to work with any amount of bookmarked regions. These regions can be assigned with individual background and text colors and description.

But if you have big and complicated data logic and want to handle all these bookmarks yourself, you can do it using the **Virtual Bookmarks** approach.  
In this mode all bookmarks' burden is handled by yourself by implementing the [`IHexVirtBookmarks`](#ihexvirtbookmarks) interface, and providing a pointer to this implementation to the **HexCtrl** by calling the [`IHexBookmarks::SetVirtualBkm`](#ihexbookmarks) method.

## [](#)Custom Colors
If you'd like to colorize data regions with your own custom colors, use the [`IHexVirtColors`](#ihexvirtcolors) interface.  
You can assign a pointer to your implementation either through [`HEXDATA::pHexVirtColors`](#hexdata) when calling [`SetData`](#setdata), or dynamically at any time via [`SetVirtualColors`](#setvirtualcolors).

The `OnHexGetColor` method of this interface takes the control's `HWND` and the requested byte offset (`u64Offset`), and returns `std::optional<HEXCOLOR>`.  
Return `std::nullopt` to use the default control colors for the given offset, or return a [`HEXCOLOR`](#hexcolor) structure with custom `clrBk` and/or `clrText` values (setting either member to `CLR_INVALID` preserves the control's default background or text color while overriding the other).

## [](#)Templates
![](docs/img/HexCtrl_Templates.jpg)  
**HexCtrl**'s templates is a powerful system of a data structures' description with a simple `.json` file. These files can be loaded through the **HexControl**'s internal template manager, or through the [API](#gettemplates).  
```json
{
  "$schema": "https://raw.githubusercontent.com/jovibor/HexCtrl/master/docs/HexCtrl.Templates.Schema.json",
  "TemplateName": "SampleTemplate",
  "Data": {
    "endianness": "little",
    "clrBk": "#999999",
    "clrText": "#FFFFFF",
    "Fields": [
      {
        "name": "First field",
        "type": "dword"
      },
      {
        "name": "MyCustomDataSingle",
        "type": "MyCustomType"
      },
      {
        "name": "CustomComplexData",
        "type": "MyCustomComplexType"
      },
      {
        "name": "ArrayOfDWORDs",
        "type": "DWORD",
        "array": 10
      },
      {
        "name": "MyCustomDataArray",
        "type": "MyCustomType",
        "array": 4
      },
      {
        "name": "Jump field",
        "type": "DWORD",
        "jump": {
          "anchor": "here",
          "direction": "forward",
          "units": "byte"
        }
      },
      {
        "name": "Dynamic array",
        "type": "dword",
        "array": {
          "sizefield": "First field",
          "limit": {
            "min": 1,
            "max": 15,
            "onbeyond": "ask"
          }
        }
      }
    ]
  },
  "CustomTypes": [
    {
      "TypeName": "MyCustomType",
      "Fields": [
        {
          "name": "myCustomTypeField1",
          "type": "DWORD"
        },
        {
          "name": "myCustomTypeField2",
          "type": "DWORD"
        }
      ]
    },
    {
      "TypeName": "MyCustomComplexType",
      "Fields": [
        {
          "name": "MyCustomTypeData1",
          "type": "MyCustomType"
        },
        {
          "name": "MyCustomTypeData2",
          "type": "MyCustomType"
        }
      ]
    }
  ]
}
```
Every such file contains the following properties:  
- **TemplateName** [mandatory, string] - the name of the template
- **Data** [mandatory, object] - main object that contains all template field's information
- **CustomTypes** [optional, array] - array of a user defined types, that can be then referenced in the **type** property of the **Fields**

**CustomTypes** objects are the same as **Fields** objects, the only difference is the **TypeName** property which **Fields** objects don't have.  

Every **Data** or **CustomType** object contains **Fields** property with actual struct members.  

**Fields** [array] - is an array of objects where every object represents a struct data member. Any such object can have its own **Fields** sub-objects, which will represent nested structs.  
The **Fields**'s properties include:
- **name** - [mandatory, string] - name of the field
- **description** - [optional, string] - field description
- **type** - [optional, string] - field type, such as:  
`bool`, `char`, `unsigned char`, `byte`, `short`, `unsigned short`, `WORD`, `long`, `unsigned long`, `int`, `unsigned int`, `dword`, `long long`, `unsigned long long`, `qword`, `float`, `double`, `time32_t`, `time64_t`, `FILETIME`, `SYSTEMTIME`, `GUID`, or any custom type defined in the **CustomTypes** section
- **size** - [optional, int] - size of the field in bytes, if the **type** field is not provided
- **array** - [optional, int or object] - It can be an **int**, meaning it's a size of the array, or it can be an object:
  ```json
  "array": {
    "sizefield": "sizefieldName",
    "limit": {
      "min": 1,
      "max": 15,
      "onbeyond": "ask"
    }
  }
  ```
  - **sizefield** - Name of the field to take the size of the array from. The field name must already be defined somewhere above in the template.
  - **limit** [optional, object] - describes limits of the **sizefield** value:
     - **min** [optional] - minimum value of the **sizefield** data
     - **max** [optional] - maximum value of the **sizefield** data
     - **onbeyond** [optional] - string, describing what to do if the **sizefield** value is beyond the limits:
       - **stop** - stop any further template processing and exit
       - **ask** - ask the user what to do next
       - **uselimit** - if the value is less than **min**, use the **min** value. If the value is bigger than **max**, use the **max** value.

- **endianness** - [optional, string] - field endianness, "little" or "big". By default all fields are little-endian.
- **clrBk** - [optional, string] - field background color
- **clrText** - [optional, string] - field text color
- **jump** - [optional, object] - field is a pointer to another place in the data
  ```json
  "jump": {
      "anchor": "dataStart",
      "direction": "forward",
      "units": "byte"
  }
  ```
    - **anchor** can be any of: **dataStart**, **dataEnd**, **fieldFirst** (or **structStart**), **fieldThis** (or **here**), or any custom offset number, e.g. **0xff**
    - **direction** can be any of: **forward**, or **backward**
    - **units** can be any of: **byte**, **word**, **dword**, **qword**, or any arbitrary number

    All names are case-insensitive.

The **endianness**, **clrBk** and **clrText** properties that locate at the same level as the **Fields** property, would mean the default properties for all the **Fields** objects of that level and below the line, unless they explicitly redefined in the field itself.  

For the available templates check the `Templates` directory.

## [](#)Methods
The **HexCtrl** has plenty of methods that you can use to manage its behavior.

### [](#)ClearData
```cpp
void ClearData();
```
Clears data from the **HexCtrl** view, not touching the data itself.

### [](#)Create
```cpp
bool Create(const HEXCREATE& hc);
```
This is the main initialization method. It takes a [`HEXCREATE`](#hexcreate) struct as an argument and returns `true` on success.

### [](#)CreateDialogCtrl
```cpp
bool CreateDialogCtrl(UINT uCtrlID, HWND hWndParent);
```
Creates **HexCtrl** from a **Custom Control** dialog's template. It takes the control ID and dialog's window handle as arguments. See **[Creating](#in-dialog)** section for more info.

### [](#)Delete
```cpp
void Delete();
```
Deletes the **HexCtrl** object. You only use this method if you want, for some reason, to manually delete the **HexCtrl** object, otherwise `IHexCtrlPtr` will invoke this method automatically.

> [!IMPORTANT]
You usually don't need to call this method unless you use the **HexCtrl** through a raw pointer. If you use **HexCtrl** in the standard way, through the `IHexCtrlPtr` pointer obtained by the [`CreateHexCtrl`](#createhexctrl) function, this method will be called automatically.

### [](#)DeleteData
```cpp
bool DeleteData(HEXSPAN hs);
```
Deletes the specified byte range in resizable [Virtual Data Mode](#virtual-data-mode) via [`IHexVirtData::OnHexDeleteData`](#ihexvirtdata) and records an undo snapshot. Returns `true` on success.

### [](#)DestroyWindow
```cpp
void DestroyWindow();
```
Destroys the **HexCtrl** main window.

### [](#)ExecuteCmd
```cpp
void ExecuteCmd(EHexCmd eCmd);
```
Executes one of the predefined commands of the [`EHexCmd`](#ehexcmd) enum. All these commands are basically replicating **HexCtrl**'s inner menu.

### [](#)GetActualWidth
```cpp
[[nodiscard]] auto GetActualWidth()const->int;
```
Returns the width of the **HexCtrl** bounding rectangle, i.e. the width of the drawn working area.

### [](#)GetBaseAddress
```cpp
[[nodiscard]] auto GetBaseAddress()const->std::uint64_t;
```
Returns the current base address offset added to flat offsets when not using [Virtual Data Mode](#virtual-data-mode).

### [](#)GetBookmarks
```cpp
[[nodiscard]] auto GetBookmarks()->IHexBookmarks*;
```
Returns a pointer to the [`IHexBookmarks`](#ihexbookmarks) interface, which responds for the bookmarks machinery.

### [](#)GetCacheSize
```cpp
[[nodiscard]] auto GetCacheSize()const->std::uint32_t;
```
Returns current cache size set in [`HEXDATA`](#hexdata).

### [](#)GetCapacity
```cpp
[[nodiscard]] auto GetCapacity()const->std::uint32_t;
```
Returns current capacity.

### [](#)GetCaretPos
```cpp
[[nodiscard]] auto GetCaretPos()const->std::uint64_t;
```
Returns the caret's position.

### [](#)GetCharsExtraSpace
```cpp
[[nodiscard]] auto GetCharsExtraSpace()const->std::uint32_t;
```
Returns extra space between chars, in pixels. This extra space can be set with the [`SetCharsExtraSpace`](#setcharsextraspace) method.

### [](#)GetCodepage
```cpp
[[nodiscard]] auto GetCodepage()const->int;
```
Returns code page that is currently in use.

### [](#)GetColors
```cpp
[[nodiscard]] auto GetColors()const->const HEXCOLORS&;
```
Returns reference to the current [`HEXCOLORS`](#hexcolors) struct.

### [](#)GetData
```cpp
[[nodiscard]] auto GetData(HEXSPAN hss)const->SpanByte;
```
Returns a span to the data offset no matter what mode the control works in.  

> [!NOTE]
In the Virtual mode returned data size can not exceed current [cache size](#getcachesize), and therefore may be less than the size acquired. In the default mode returned pointer is just an offset from the data pointer set in the [`SetData`](#setdata) method.

### [](#)GetDataSize
```cpp
[[nodiscard]] auto GetDataSize()const->std::uint64_t;
```
Returns currently set data size.

### [](#)GetDateInfo
```cpp
[[nodiscard]] auto GetDateInfo()const->std::tuple<std::uint32_t, wchar_t>;
```
Returns tuple of the current [date format-ordering specifier](https://docs.microsoft.com/en-us/windows/win32/intl/locale-idate), and date separator.

### [](#)GetDlgItemHandle
```cpp
[[nodiscard]] auto GetDlgItemHandle(EHexDlgItem eItem)const->HWND;
```
Returns `HWND` of a dialog's internal child control.

### [](#)GetFont
```cpp
[[nodiscard]] auto GetFont(bool fMain = true)const->LOGFONTW;
```
Returns current main font if `fMain` is `true`, and infobar font if `fMain` is `false`.

### [](#)GetGroupSize
```cpp
[[nodiscard]] auto GetGroupSize()const->std::uint32_t;
```
Returns current data grouping size.

### [](#)GetHWND
```cpp
[[nodiscard]] auto GetHWND()const->HWND;
``` 
Returns HWND of the HexCtrl main window.

### [](#)GetMenuHandle
```cpp
[[nodiscard]] auto GetMenuHandle()const->HMENU;
```
Returns a `HMENU` handle of the **HexCtrl** context menu. You can use this handle to customize menu for your needs.  
**HexCtrl**'s internal menu uses `ID`s starting from `0x8001`. So if you wish to add your own new menu, assign menu `ID` starting from `0x9000` to not interfere.  
When the user clicks custom menu, control sends `WM_NOTIFY` message to its parent window with `LPARAM` pointing to [`HEXMENUINFO`](#hexmenuinfo) with its `hdr.code` member set to `HEXCTRL_MSG_MENUCLICK` and `wMenuID` field containing `ID` of the menu clicked.

### [](#)GetPagesCount
```cpp
[[nodiscard]] auto GetPagesCount()const->std::uint64_t;
```
Returns current count of pages set by the [`SetPageSize`](#setpagesize) method.

### [](#)GetPagePos
```cpp
[[nodiscard]] auto GetPagePos()const->std::uint64_t;
```
Returns a page number that the cursor stays at.

### [](#)GetPageSize
```cpp
[[nodiscard]] auto GetPageSize()const->std::uint32_t;
```
Returns current page size set by the [`SetPageSize`](#setpagesize) method.

### [](#)GetScrollRatio
```cpp
[[nodiscard]] auto GetScrollRatio()const->std::tuple<float, bool>;
```
Returns tuple of the current scroll ratio and `fLines` flag set by the [`SetScrollRatio`](#setscrollratio) method.

### [](#)GetSelection
```cpp
[[nodiscard]] auto GetSelection()const->SpanCHexSpan;
```
Returns `SpanCHexSpan` with the offsets and sizes of the current selection.

### [](#)GetTemplates
```cpp
[[nodiscard]] auto GetTemplates()->IHexTemplates*;
```
Returns pointer to the internal [`IHexTemplates`](#ihextemplates) interface that is responsible for templates machinery.

### [](#)GetUnprintableChar
```cpp
[[nodiscard]] auto GetUnprintableChar()const->wchar_t;
```
Returns replacement char for unprintable characters.

### [](#)GetWndHandle
```cpp
[[nodiscard]] auto GetWndHandle(EHexWnd eWnd, bool fCreate = true)const->HWND;
```
Returns `HWND` for **HexCtrl**'s main window or one of its [`internal dialogs`](#ehexwnd). If `fCreate` flag is `true`, the dialog window will be created first before returning, if it was not already.

### [](#)GoToOffset
```cpp
void GoToOffset(std::uint64_t u64Offset, int iPosAt = 0);
```
Go to the given offset. The second argument `iPosAt` can take three values:  
* `-1` - offset will appear at the top line
* &nbsp; `0` - offset will appear in the center
* &nbsp; `1` - offset will appear at the bottom line

### [](#)HasSelection
```cpp
[[nodiscard]] bool HasSelection()const;
```
Returns `true` if **HexCtrl** has any area selected.

### [](#)HitTest
```cpp
[[nodiscard]] auto HitTest(POINT pt, bool fScreen = true)const->std::optional<HEXHITTEST>;
```
Hit testing of given point in a screen `fScreen = true`, or client `fScreen = false` coordinates. In case of success returns [`HEXHITTEST`](#hexhittest) structure.

### [](#)InsertData
```cpp
bool InsertData(std::uint64_t u64Offset, SpanCByte spnData);
```
Inserts `spnData` at `u64Offset` (including `u64Offset == GetDataSize()` to append at **EOF**) in resizable [Virtual Data Mode](#virtual-data-mode) via [`IHexVirtData::OnHexInsertData`](#ihexvirtdata) and records an undo snapshot. Returns `true` on success.

### [](#)IsAutoFitCapacity
```cpp
[[nodiscard]] bool IsAutoFitCapacity()const;
```
Returns `true` if auto-fit capacity mode is enabled, `false` otherwise.

### [](#)IsCmdAvail
```cpp
[[nodiscard]] bool IsCmdAvail(EHexCmd eCmd)const;
```
Returns `true` if the given command can be executed at the moment, `false` otherwise.

### [](#)IsCreated
```cpp
[[nodiscard]] bool IsCreated()const;
```
Shows whether **HexCtrl** is created or not.

### [](#)IsDataSet
```cpp
[[nodiscard]] bool IsDataSet()const;
```
Shows whether a data was set to **HexCtrl** or not.

### [](#)IsHexCharsUpper
```cpp
[[nodiscard]] bool IsHexCharsUpper()const;
```
Shows if hex chars printed in UPPER or lower case.

### [](#)IsInfoBarShown
```cpp
[[nodiscard]] bool IsInfoBarShown()const;
```
Whether the bottom info bar is currently shown or not.

### [](#)IsInsertMode
```cpp
[[nodiscard]] bool IsInsertMode()const;
```
Returns `true` if the caret is currently in Insert (`INS`) mode, or `false` if in Overwrite (`OVR`) mode.

### [](#)IsMutable
```cpp
[[nodiscard]] bool IsMutable()const;
```
Shows whether **HexCtrl** is currently in edit mode or not.

### [](#)IsOffsetAsHex
```cpp
[[nodiscard]] bool IsOffsetAsHex()const;
```
Is "Offset" currently represented as Hex or as Decimal. It can be changed by double clicking at offset area.

### [](#)IsOffsetVisible
```cpp
[[nodiscard]] auto IsOffsetVisible(std::uint64_t u64Offset)const->HEXVISION;
```
Checks for offset visibility and returns [`HEXVISION`](#hexvision) as a result.

### [](#)IsResizable
```cpp
[[nodiscard]] bool IsResizable()const;
```
Returns `true` if data resizing (inserting/deleting bytes) is currently enabled in [Virtual Data Mode](#virtual-data-mode).

### [](#)IsVirtual
```cpp
[[nodiscard]] bool IsVirtual()const;
```
Returns `true` if **HexCtrl** currently works in [Virtual Data Mode](#virtual-data-mode).

### [](#)MapFlatToVirtual
```cpp
[[nodiscard]] auto MapFlatToVirtual(std::uint64_t u64OffsetFlat)const->std::optional<std::uint64_t>;
```
Translates a zero-based flat byte offset into its corresponding virtual address via [`IHexVirtData`](#onhexmapflattovirtual--onhexmapvirtualtoflat) in [Virtual Data Mode](#virtual-data-mode), or `u64BaseAddress + u64OffsetFlat` otherwise. Returns `std::nullopt` if `u64OffsetFlat` is out of bounds or cannot be mapped.

### [](#)MapVirtualToFlat
```cpp
[[nodiscard]] auto MapVirtualToFlat(std::uint64_t u64OffsetVirt)const->std::optional<std::uint64_t>;
```
Maps a virtual address back to its zero-based flat byte offset via [`IHexVirtData`](#onhexmapflattovirtual--onhexmapvirtualtoflat) in [Virtual Data Mode](#virtual-data-mode), or `u64OffsetVirt - u64BaseAddress` otherwise. Returns `std::nullopt` if the address is unmapped or out of bounds.

### [](#)ModifyData
```cpp
void ModifyData(const HEXMODIFY& hm);
```
Modify data currently set in **HexCtrl**, see the [`HEXMODIFY`](#hexmodify) struct for details.

### [](#)PreTranslateMsg
```cpp
[[nodiscard]] bool PreTranslateMsg(MSG* pMsg);
```
The **HexCtrl** has many internal dialog windows. In order for dialog keyboard navigation to work correctly, this method must be hooked into your app's main message loop before `TranslateMessage` and `DispatchMessage`, or into MFC's `PreTranslateMessage` virtual function.
```cpp
while (GetMessageW(&msg, nullptr, 0, 0)) {
    if (!TranslateAcceleratorW(msg.hwnd, hAccelTable, &msg)) {
        if (!m_myHex->PreTranslateMsg(&msg)) { //Process further only if it returns false.
            TranslateMessage(&msg);
            DispatchMessageW(&msg);
        }
    }
}
```
If this method returns `true` it means that no further message processing should be made, **HexCtrl** has done all processing by itself.

### [](#)Redraw
```cpp
void Redraw();
```
Redraws main window.

### [](#)SetAutoFitCapacity
```cpp
void SetAutoFitCapacity(bool fAutoFit);
```
Enables or disables auto-fit capacity mode, which automatically adjusts the row capacity to fit the **HexCtrl**'s client width. Calling [`SetCapacity`](#setcapacity) manually disables this mode.

### [](#)SetBaseAddress
```cpp
void SetBaseAddress(std::uint64_t u64BaseAddr);
```
Sets a base address offset added to flat offsets for display and address mapping when not using [Virtual Data Mode](#virtual-data-mode).

### [](#)SetCacheSize
```cpp
void SetCacheSize(std::uint32_t u32Size);
```
Sets the data cache size (in bytes, minimum 64 KB) used in [Virtual Data Mode](#virtual-data-mode).

### [](#)SetCapacity
```cpp
void SetCapacity(std::uint32_t u32Capacity);
```
Sets **HexCtrl**'s current capacity.

### [](#)SetCaretPos
```cpp
void SetCaretPos(std::uint64_t u64Offset, bool fHighLow = true);
```
Sets the caret to the given offset. The `fHighLow` flag shows which part of the hex chunk, low or high, a caret must be set to.

### [](#)SetCharsExtraSpace
```cpp
void SetCharsExtraSpace(std::uint32_t u32Space);
```
Sets extra space to add between chars, in pixels.

### [](#)SetCodepage
```cpp
void SetCodepage(int iCodepage);
```
Sets the code page for the **HexCtrl**'s text area. Takes [code page identifier](https://docs.microsoft.com/en-us/windows/win32/intl/code-page-identifiers) as an argument, or `-1` for default **ASCII**-only characters, or `0` for **UTF-16**.

### [](#)SetColors
```cpp
void SetColors(const HEXCOLORS& hc);
```
Sets all the colors for the control. Takes [`HEXCOLORS`](#hexcolors) as the argument.

### [](#)SetConfig
```cpp
bool SetConfig(std::wstring_view wsvPath);
```
Sets the path to a JSON config file with keybindings to use in **HexCtrl**, or empty path (`L""`) for default. This file is using [`EHexCmd`](#ehexcmd) enum values as keys and strings array as values:
```json
{
    "CMD_SEARCH_DLG": [ "ctrl+f", "ctrl+h" ],
    "CMD_SEARCH_NEXT": [ "f3" ],
    "CMD_SEARCH_PREV": [ "shift+f3" ]
}
```
For default values see the [`IDR_HEXCTRL_JSON_KEYBIND.json`](https://github.com/jovibor/HexCtrl/blob/master/HexCtrl/res/IDR_HEXCTRL_JSON_KEYBIND.json) file from the project sources.

### [](#)SetData
```cpp
void SetData(const HEXDATA& hd);
```
Main method to set data for **HexCtrl**. It takes [`HEXDATA`](#hexdata) struct as an argument.  

### [](#)SetDateInfo
```cpp
void SetDateInfo(std::uint32_t u32Format, wchar_t wchSepar);
```
Sets [date format-ordering specifier](https://docs.microsoft.com/en-us/windows/win32/intl/locale-idate), along with date separator.

### [](#)SetDlgProperties
```cpp
void SetDlgProperties(EHexWnd eWnd, std::uint64_t u64Flags);
```
Sets various properties to the **HexCtrl**'s internal dialogs, in form of flags. Flags can be combined together with the OR (`|`) operation.  
Available flags:
```cpp
HEXCTRL_FLAG_DLG_NOESC //Prevent dialog from closing on Esc key.
```

### [](#)SetFont
```cpp
void SetFont(const LOGFONTW& lf, bool fMain = true);
```
Sets new main font for the **HexCtrl** if `fMain` is `true`, or infobar font when `fMain` is `false`. This font has to be monospaced.

### [](#)SetGroupSize
```cpp
void SetGroupSize(std::uint32_t u32Size);
```
Sets current data grouping size in bytes.

### [](#)SetHexCharsUpper
```cpp
void SetHexCharsUpper(bool fUpper);
```
Sets printed hex chars to an UPPER or lower case.

### [](#)SetInsertMode
```cpp
void SetInsertMode(bool fInsert);
```
Sets Insert (`true`) or Overwrite (`false`) mode when [`IsResizable`](#isresizable) is enabled.

### [](#)SetMenuItem
```cpp
void SetMenuItem(EHexMenuItem eItem, const MENUITEMINFOW& mii);
```
Sets a standard Windows [`MENUITEMINFOW`](https://learn.microsoft.com/windows/win32/api/winuser/ns-winuser-menuiteminfow) struct data to one of the **HexCtrl** menu items.

### [](#)SetMutable
```cpp
void SetMutable(bool fMutable);
```
Enables or disables mutable mode, in which all data can be modified.

### [](#)SetOffsetAsHex
```cpp
void SetOffsetAsHex(bool fAsHex);
```
Sets a hex or decimal data format for the offset area.

### [](#)SetPageSize
```cpp
void SetPageSize(std::uint32_t u32Size, std::wstring_view wsvName = L"Page");
```
Sets the size of the page to draw the divider line between. This size should be multiple to the current [capacity](#setcapacity) size to take effect. The second argument sets the name to be displayed in the bottom info area of the **HexCtrl** ("Page", "Sector", etc...).  
To remove the divider just set `u32Size` to 0.

### [](#)SetRedraw
```cpp
void SetRedraw(bool fRedraw);
```
Enables or disables redrawing of the main **HexCtrl** window. Pass `false` to prevent repaints while performing multiple updates (such as modifying data or changing visual settings), and `true` to re-enable drawing and immediately redraw the control.

### [](#)SetResizable
```cpp
void SetResizable(bool fResizable);
```
Enables or disables resizable mode when using a mutable [Virtual Data Mode](#virtual-data-mode) handler.

### [](#)SetScrollRatio
```cpp
void SetScrollRatio(float flRatio, bool fLines);
```
Sets the scroll amount for one scroll-page. Page is the one mouse-wheel tick or page-down key. When `fLines` is `true` the `flRatio` is the amount of text lines to scroll. When it's `false` `flRatio` is a ratio of visible screen height to scroll.

### [](#)SetSelection
```cpp
void SetSelection(SpanCHexSpan spnSel, bool fHighlight = false);
```
Sets current selection or highlight in the selection, if `fHighlight` is `true`.

### [](#)SetUnprintableChar
```cpp
void SetUnprintableChar(wchar_t wch);
```
Sets replacement char for unprintable characters.

### [](#)SetVirtualColors
```cpp
void SetVirtualColors(IHexVirtColors* pHexVirtColors);
```
Sets a pointer to the [`IHexVirtColors`](#ihexvirtcolors) interface for custom cell coloring, or `nullptr` to disable it.

### [](#)SetVirtualData
```cpp
void SetVirtualData(IHexVirtData* pHexVirtData);
```
Sets a pointer to the [`IHexVirtData`](#ihexvirtdata) interface to enable [Virtual Data Mode](#virtual-data-mode), or `nullptr` to disable it.

### [](#)SetWindowPos
```cpp
void SetWindowPos(HWND hWndAfter, int iX, int iY, int iWidth, int iHeight, UINT uFlags = SWP_NOACTIVATE | SWP_NOZORDER);
```
Sets **HexCtrl** window position. This method replicates behavior of the [`SetWindowPos`](https://learn.microsoft.com/en-us/windows/win32/api/winuser/nf-winuser-setwindowpos) Windows function.

### [](#)ShowInfoBar
```cpp
void ShowInfoBar(bool fShow, HEXINFOBAR hib = { });
```
Show/hide InfoBar, and set what data to show.

## [](#)Structures
Below are listed all **HexCtrl**'s structures.

### [](#)HEXBKM
Main bookmarks structure, used with the [IHexBookmarks](#ihexbookmarks) interface.
```cpp
struct HEXBKM {
    VecHexSpan    vecSpan;     //Vector of offsets and sizes.
    std::wstring  wstrDesc;    //Bookmark description.
    std::uint64_t ullID { };   //Bookmark ID, assigned internally on creation by framework.
    std::uint64_t ullData { }; //User defined custom data.
    HEXCOLOR      stClr;       //Bookmark bk/text color.
};
using PCHEXBKM = const HEXBKM*;
using SpanCHexBkm = std::span<const HEXBKM>;
```
The member `vecSpan` is of a `std::vector<HEXSPAN>` type because a bookmark may have few non adjacent areas. For instance, when selection is made as a block, with <kbd>Alt</kbd> pressed.


### [](#)HEXBKMINFO
Bookmark information struct.
```cpp
struct HEXBKMINFO {
    NMHDR    hdr { };  //Standard Windows header.
    PCHEXBKM pBkm { }; //Bookmark pointer.
};
using PHEXBKMINFO = HEXBKMINFO*;
```

### [](#)HEXCOLOR
Background and Text color struct.
```cpp
struct HEXCOLOR {
    COLORREF clrBk { CLR_INVALID };   //Bk color.
    COLORREF clrText { CLR_INVALID }; //Text color.
    auto operator<=>(const HEXCOLOR&)const = default;
};
using PHEXCOLOR = HEXCOLOR*;
```

### [](#)HEXCOLORS
This structure contains all colors for fonts, background, and all other visual stuff. All these colors have their default values, so you don't have to set them all during **HexCtrl** creation, if you don't want to.
```cpp
struct HEXCOLORS {
    COLORREF clrFontCaption { RGB(0, 0, 180) };                    //Caption font color
    COLORREF clrFontHex { ::GetSysColor(COLOR_WINDOWTEXT) };       //Hex-chunks font color.
    COLORREF clrFontText { ::GetSysColor(COLOR_WINDOWTEXT) };      //Text font color.
    COLORREF clrFontOffset { RGB(0, 0, 180) };                     //Offset font color.
    COLORREF clrFontSel { ::GetSysColor(COLOR_HIGHLIGHTTEXT) };    //Selected hex/text font color.
    COLORREF clrFontBkm { ::GetSysColor(COLOR_WINDOWTEXT) };       //Bookmarks font color.
    COLORREF clrFontDataInterp { ::GetSysColor(COLOR_HIGHLIGHTTEXT) }; //Data Interpreter text/hex font color.
    COLORREF clrFontInfoParam { ::GetSysColor(COLOR_WINDOWTEXT) }; //Font color of the Info bar parameters.
    COLORREF clrFontInfoData { RGB(0, 0, 180) };                   //Font color of the Info bar data.
    COLORREF clrFontCaret { ::GetSysColor(COLOR_HIGHLIGHTTEXT) };  //Caret font color.
    COLORREF clrBk { ::GetSysColor(COLOR_WINDOW) };                //Whole client area background color.
    COLORREF clrBkHex { ::GetSysColor(COLOR_WINDOW) };             //Hex area background color.
    COLORREF clrBkText { ::GetSysColor(COLOR_WINDOW) };            //Text area background color.
    COLORREF clrBkOffset { ::GetSysColor(COLOR_WINDOW) };          //Offset area background color.
    COLORREF clrBkSel { ::GetSysColor(COLOR_HIGHLIGHT) };          //Background color of the selected Hex/Text.
    COLORREF clrBkBkm { RGB(240, 240, 0) };                        //Bookmarks background color.
    COLORREF clrBkDataInterp { RGB(147, 58, 22) };                 //Data Interpreter Bk color.
    COLORREF clrBkInfoBar { ::GetSysColor(COLOR_3DFACE) };         //Background color of the bottom Info bar.
    COLORREF clrBkCaret { RGB(0, 0, 255) };                        //Caret background color.
    COLORREF clrBkCaretSel { RGB(0, 0, 200) };                     //Caret background color in selection.
    COLORREF clrLinesMain { ::GetSysColor(COLOR_SCROLLBAR) };      //Main window and pages lines color.
    COLORREF clrLinesTempl { ::GetSysColor(COLOR_WINDOWTEXT) };    //Templates data confining lines color.
    COLORREF clrScrollBar { ::GetSysColor(COLOR_3DFACE) };         //Scrollbar color.
    COLORREF clrScrollThumb { ::GetSysColor(COLOR_SCROLLBAR) };    //Scrollbar thumb color.
    COLORREF clrScrollArrow { ::GetSysColor(COLOR_GRAYTEXT) };     //Scrollbar arrow color.
};
using PCHEXCOLORS = const HEXCOLORS*;
```

### [](#)HEXCREATE
The main initialization struct used for the **HexCtrl** creation.
```cpp
struct HEXCREATE {
    HINSTANCE       hInstRes { };           //Hinstance of the HexCtrl resources, nullptr for current module.
    HWND            hWndParent { };         //Parent window handle.
    PCHEXCOLORS     pColors { };            //HexCtrl colors, nullptr for default.
    const LOGFONTW* pLogFont { };           //Monospaced font for HexCtrl, nullptr for default.
    RECT            rect { };               //Initial window rect.
    UINT            uID { };                //Control ID if it's a child window.
    DWORD           dwStyle { };            //Window styles.
    DWORD           dwExStyle { };          //Extended window styles.
    std::uint32_t   dwCapacity { 16UL };    //Initial capacity size.
    std::uint32_t   dwGroupSize { 1UL };    //Initial data grouping size.
    float           flScrollRatio { 1.0F }; //Either a screen-ratio or lines amount to scroll with Page-scroll (mouse-wheel).
    bool            fScrollLines { false }; //Treat flScrollRatio as screen-ratio (false) or as amount of lines (true).
    bool            fInfoBar { true };      //Show bottom Info bar or not.
    bool            fOffsetHex { true };    //Show offset digits as Hex or Decimal.
    bool            fAutoFitCapacity { false }; //Automatically adjust capacity to fit window width.
    bool            fCustom { false };      //If it's a custom control in a dialog.
};
```
#### Members:
**HINSTANCE hInstRes**  

The `hInstRes` member allows you to provide an alternative `HINSTANCE` of a module where all **HexCtrl** resources (dialogs, menu, etc...) reside. By default **HexCtrl** uses its current module, whether it's a `.exe` or `.dll`.

**DWORD dwStyle**  

Standard [window style](https://docs.microsoft.com/en-us/windows/win32/winmsg/window-styles) for the main **HexCtrl** window.

**DWORD dwExStyle**  

Standard [extended window style](https://docs.microsoft.com/en-us/windows/win32/winmsg/extended-window-styles) for the main **HexCtrl** window.

### [](#)HEXDATA
The main struct to set a data to display in the **HexCtrl**.
```cpp
struct HEXDATA {
    SpanByte        spnData;                   //Data span to display.
    IHexVirtData*   pHexVirtData { };          //Pointer for VirtualData mode.
    IHexVirtColors* pHexVirtColors { };        //Pointer for Custom Colors class.
    std::uint64_t   u64BaseAddress { 0 };      //Base address offset for non-virtual mode.
    std::uint32_t   dwCacheSize { 0x800000U }; //Data cache size for VirtualData mode.
    bool            fMutable { false };        //Is data mutable or read-only.
    bool            fResizable { false };      //Is data resizable in virtual mode (insert/delete bytes).
    bool            fHighLatency { false };    //Do not redraw until scroll thumb is released.
};
```

### [](#)HEXHITTEST
Structure is used in [`HitTest`](#hittest) method.
```cpp
struct HEXHITTEST {
    std::uint64_t ullOffset { };     //Offset.
    bool          fIsText { false }; //Is cursor at Text or Hex area.
    bool          fIsHigh { false }; //Is it High or Low part of the byte.
};
```

### [](#)HEXINFOBAR
This tiny flag structure is used in the [`ShowInfoBar`](#showinfobar) method to set what data to show in the InfoBar.
```cpp
struct HEXINFOBAR {
    bool fCaret : 1 {true};
    bool fPage : 1 {true};
    bool fSelection : 1 {true};
    bool fMutable : 1 {true};
    bool fInsertMode : 1 {true};
    bool fDataSize : 1 {true};
};
```

### [](#)HEXMENUINFO
Menu information struct.
```cpp
struct HEXMENUINFO {
    NMHDR hdr { };        //Standard Windows header.
    POINT pt { };         //Mouse position when clicked.
    WORD  wMenuID { };    //Menu identifier.
    bool  fShow { true }; //Whether to show menu or not, in case of HEXCTRL_MSG_CONTEXTMENU.
};
using PHEXMENUINFO = HEXMENUINFO*;
```

### [](#)HEXMODIFY
This struct is used to represent data modification parameters.  
When `eModifyMode` equals to `MODIFY_ONCE` bytes from the `spnOperData` just replace corresponding data bytes as is.
If `eModifyMode` equals to `MODIFY_REPEAT` then block by block replacement takes place within each span in `vecSpan`.
> [!NOTE]
> If a span in the vecSpan has `ullSize` == 7, `spnOperData` is `030405`, and the original bytes are all zeros, then after the modification the bytes in that span will be `03040503040500`.

If `eModifyMode` equals to `MODIFY_OPERATION` then the `eOperMode` shows what operation is performed on the data. 
```cpp
struct HEXMODIFY {
    EHexModifyMode eModifyMode { };      //Modify mode.
    EHexOperMode   eOperMode { };        //Operation mode, used if eModifyMode == MODIFY_OPERATION.
    EHexDataType   eDataType { };        //Data type of the underlying data, used if eModifyMode == MODIFY_OPERATION.
    SpanCByte      spnOperData;          //Span of the data to modify with, operation data.
    VecHexSpan     vecSpan;              //Vector of data offsets and sizes to modify.
    bool           fBigEndian { false }; //Treat data as the big endian, used if eModifyMode == MODIFY_OPERATION.
};
```

### [](#)HEXSPAN
This struct is used mostly in selection and bookmarking routines. It holds offset and size of the data region.
```cpp
struct HEXSPAN {
    std::uint64_t ullOffset { };
    std::uint64_t ullSize { };
};
using VecHexSpan = std::vector<HEXSPAN>;
using SpanCHexSpan = std::span<const HEXSPAN>;
```

### [](#)HEXTEMPLATEAPPLIED
This struct holds the template file path and applied offset, returned by [`IHexTemplates::GetAllApplied`](#ihextemplatesgetallapplied).
```cpp
struct HEXTEMPLATEAPPLIED {
    std::wstring  wstrFilePath;
    std::uint64_t u64Offset { };
};
using VecHexTemplatesApplied = std::vector<HEXTEMPLATEAPPLIED>;
```

### [](#)HEXTEMPLATELIMIT
This struct is used in conjunction with the [`HEXCTRL_MSG_TEMPL_LIMIT`](#hexctrl_msg_templ_limit) message.  
The `u64ActualData` field must be set in response to this message, initially it contains actual data from the **HexCtrl**. If the `fCancel` field is set to `true`, any further template processing will be canceled.  
If this message is not processed, the actual data from the **HexCtrl** will be used.
```cpp
struct HEXTEMPLATELIMIT {
    NMHDR         hdr { };               //Standard Windows header.
    std::wstring  wstrTemplateName { };  //Template name.
    std::wstring  wstrSizeFieldName { }; //The `sizefield` value from template.
    std::uint64_t u64LimitMin { };       //The 'limit' field 'min' value.
    std::uint64_t u64LimitMax { };       //The 'limit' field 'max' value.
    std::uint64_t u64ActualData { };     //Actual data from the HexCtrl.
    bool          fCancel { };           //If set, cancel any further template processing.
};
using PHEXTEMPLATELIMIT = HEXTEMPLATELIMIT*;
```

### [](#)HEXVISION
This struct is returned from [`IsOffsetVisible`](#isoffsetvisible) method. Two members `i8Vert` and `i8Horz` represent vertical and horizontal visibility respectively. These members can be in three different states:
* `-1` — offset is higher, or at the left, of the visible area.
* &nbsp; `1` — offset is lower, or at the right.
* &nbsp; `0` — offset is visible.

```cpp
struct HEXVISION {
    std::int8_t i8Vert { }; //Vertical offset.
    std::int8_t i8Horz { }; //Horizontal offset.
    explicit operator bool()const { return i8Vert == 0 && i8Horz == 0; }; //For test simplicity: if(IsOffsetVisible()).
};
```

## [](#)Interfaces

### [](#)IHexBookmarks
This interface is responsible for the **HexCtrl**'s bookmarks machinery. To obtain a pointer to this interface use the [`GetBookmarks`](#getbookmarks) method.

#### [](#)IHexBookmarks::AddBkm
```cpp
auto AddBkm(const HEXBKM& bkm)->std::uint64_t;
```
Adds new bookmark to the control, returns created bookmark's ID.

**Example:**
```cpp
HEXBKM bkm;
bkm.vecSpan.emplace_back(0x1, 10);
bkm.stClr.clrBk = RGB(0, 255, 0);
bkm.stClr.clrText = RGB(255, 255, 255);
bkm.wstrDesc = L"My bookmark, with green bk and white text.";
m_myHex->GetBookmarks()->AddBkm(bkm);
```

#### [](#)IHexBookmarks::GetAllBkms
```cpp
[[nodiscard]] auto GetAllBkms()const->SpanCHexBkm;
```
Returns span of all bookmarks.

#### [](#)IHexBookmarks::GetByID
```cpp
[[nodiscard]] auto GetByID(std::uint64_t u64ID)const->PCHEXBKM;
```
Get bookmark by ID.

#### [](#)IHexBookmarks::GetByIndex
```cpp
[[nodiscard]] auto GetByIndex(std::uint64_t u64Index)const->PCHEXBKM;
```
Get bookmark by index.

#### [](#)IHexBookmarks::GetCount
```cpp
[[nodiscard]] auto GetCount()const->std::uint64_t;
```
Get bookmarks' count.

#### [](#)IHexBookmarks::HitTest
```cpp
[[nodiscard]] auto HitTest(std::uint64_t u64Offset)const->PCHEXBKM;
```
Test given offset and retrieves a pointer to [`HEXBKM`](#hexbkm) if offset contains a bookmark.

#### [](#)IHexBookmarks::RemoveAll
```cpp
void RemoveAll();
```
Removes all bookmarks.

#### [](#)IHexBookmarks::RemoveByID
```cpp
void RemoveByID(std::uint64_t u64ID);
```
Removes bookmark with the given ID.

#### [](#)IHexBookmarks::SetVirtualBkm
```cpp
void SetVirtualBkm(IHexVirtBookmarks* pVirtBkm);
```
Sets a pointer for working in the [Virtual Bookmarks](#virtual-bookmarks) mode. To disable this mode and revert back to classical approach set the `nullptr`.

#### [](#)IHexBookmarks::UpdateBkm
```cpp
void UpdateBkm(const HEXBKM& bkm);
```
Updates given bookmark.

### [](#)IHexTemplates
This interface is responsible for templates machinery in the **HexCtrl**. It can be obtained using the [`GetTemplates`](#gettemplates) method.

#### [](#)IHexTemplates::AddTemplateFile
```cpp
bool AddTemplateFile(const wchar_t* pwszFilePath);
```
Adds a template `.json` file to the internal list of templates. Returns `true` on success.

#### [](#)IHexTemplates::ApplyTemplate
```cpp
auto ApplyTemplate(const wchar_t* pwszFilePath, std::uint64_t u64Offset)->std::optional<std::uint64_t>;
```
Applies the specified template starting at `u64Offset` and returns an optional applied template ID (`u64TemplateID`) on success.

#### [](#)IHexTemplates::DisapplyAll
```cpp
void DisapplyAll();
```
Disapplies all currently applied templates from the data.

#### [](#)IHexTemplates::DisapplyByID
```cpp
void DisapplyByID(std::uint64_t u64TemplateID);
```
Disapplies an applied template by its `u64TemplateID` (returned by [`ApplyTemplate`](#ihextemplatesapplytemplate)).

#### [](#)IHexTemplates::DisapplyByOffset
```cpp
void DisapplyByOffset(std::uint64_t u64Offset);
```
Disapplies any template applied at the given `u64Offset`.

#### [](#)IHexTemplates::GetAllApplied
```cpp
[[nodiscard]] auto GetAllApplied()const->VecHexTemplatesApplied;
```
Returns a `std::vector<HEXTEMPLATEAPPLIED>` containing the file paths and offsets of all currently applied templates.

#### [](#)IHexTemplates::GetTemplateFilesList
```cpp
[[nodiscard]] auto GetTemplateFilesList()const->std::vector<std::wstring>;
```
Returns a list of file paths for all templates currently loaded in the internal list.

#### [](#)IHexTemplates::RemoveAllTemplates
```cpp
void RemoveAllTemplates();
```
Disapplies all active templates and clears the internal template files list.

#### [](#)IHexTemplates::RemoveTemplateFile
```cpp
void RemoveTemplateFile(const wchar_t* pwszFilePath);
```
Removes the specified template file from the internal list.

#### [](#)IHexTemplates::ShowTooltips
```cpp
void ShowTooltips(bool fShow);
```
Enables or disables tooltips when hovering over applied template fields.

### [](#)IHexVirtBookmarks
This interface is used in the [`IHexBookmarks::SetVirtualBkm`](#ihexbookmarkssetvirtualbkm) method to enable [Virtual Bookmarks](#virtual-bookmarks) mode. Derive your own class from `IHexVirtBookmarks` and implement all of its pure virtual methods to manage bookmark storage externally.

#### [](#)IHexVirtBookmarks::OnHexBkmAdd
```cpp
virtual auto OnHexBkmAdd(HWND hWnd, const HEXBKM& bkm)->std::uint64_t = 0;
```
Called when a new bookmark is added. Should store the bookmark and return its unique ID.

#### [](#)IHexVirtBookmarks::OnHexBkmGetByID
```cpp
[[nodiscard]] virtual auto OnHexBkmGetByID(HWND hWnd, std::uint64_t u64ID)->PCHEXBKM = 0;
```
Called to retrieve a pointer to a [`HEXBKM`](#hexbkm) structure by its ID, or `nullptr` if not found.

#### [](#)IHexVirtBookmarks::OnHexBkmGetByIndex
```cpp
[[nodiscard]] virtual auto OnHexBkmGetByIndex(HWND hWnd, std::uint64_t u64Index)->PCHEXBKM = 0;
```
Called to retrieve a pointer to a [`HEXBKM`](#hexbkm) structure by its zero-based index, or `nullptr` if out of range.

#### [](#)IHexVirtBookmarks::OnHexBkmGetCount
```cpp
[[nodiscard]] virtual auto OnHexBkmGetCount(HWND hWnd)->std::uint64_t = 0;
```
Called to retrieve the total count of bookmarks.

#### [](#)IHexVirtBookmarks::OnHexBkmHitTest
```cpp
[[nodiscard]] virtual auto OnHexBkmHitTest(HWND hWnd, std::uint64_t u64Offset)->PCHEXBKM = 0;
```
Called to check whether `u64Offset` falls within any bookmark. Should return a pointer to the matching [`HEXBKM`](#hexbkm), or `nullptr` otherwise.

#### [](#)IHexVirtBookmarks::OnHexBkmRemoveAll
```cpp
virtual void OnHexBkmRemoveAll(HWND hWnd) = 0;
```
Called when all bookmarks are requested to be removed.

#### [](#)IHexVirtBookmarks::OnHexBkmRemoveByID
```cpp
virtual void OnHexBkmRemoveByID(HWND hWnd, std::uint64_t u64ID) = 0;
```
Called to remove the bookmark matching `u64ID`.

#### [](#)IHexVirtBookmarks::OnHexBkmUpdate
```cpp
virtual void OnHexBkmUpdate(HWND hWnd, const HEXBKM& bkm) = 0;
```
Called when an existing bookmark's properties (such as description, spans, or colors) are updated.

### [](#)IHexVirtColors
```cpp
class IHexVirtColors {
public:
    virtual ~IHexVirtColors() = default;
    [[nodiscard]] virtual auto OnHexGetColor(HWND hWnd, std::uint64_t u64Offset) -> std::optional<HEXCOLOR> = 0;
};
```

### [](#)IHexVirtData
```cpp
class IHexVirtData {
public:
    virtual ~IHexVirtData() = default;
    [[nodiscard]] virtual auto OnHexDeleteData(HWND hWnd, HEXSPAN hs) -> std::optional<std::uint64_t> { return std::nullopt; }
    [[nodiscard]] virtual auto OnHexGetData(HWND hWnd, HEXSPAN hs) -> SpanByte = 0;
    [[nodiscard]] virtual auto OnHexInsertData(HWND hWnd, std::uint64_t u64Offset, SpanCByte spnData) -> std::optional<std::uint64_t> { return std::nullopt; }
    [[nodiscard]] virtual auto OnHexMapFlatToVirtual(HWND hWnd, std::uint64_t u64OffsetFlat) -> std::optional<std::uint64_t> { return u64OffsetFlat; }
    [[nodiscard]] virtual auto OnHexMapVirtualToFlat(HWND hWnd, std::uint64_t u64OffsetVirt) -> std::optional<std::uint64_t> { return u64OffsetVirt; }
    virtual void OnHexSetData(HWND hWnd, HEXSPAN hs, SpanCByte spnData) { };
};
```

#### [](#)IHexVirtData::OnHexGetData
```cpp
[[nodiscard]] virtual auto OnHexGetData(HWND hWnd, HEXSPAN hs) -> SpanByte = 0;
```
Called whenever **HexCtrl** needs to read a slice of bytes (for rendering, searching, copying, or undo snapshots) starting at `hs.ullOffset` of up to `hs.ullSize` bytes.  
Return a writable `SpanByte` pointing to the backing buffer for that range, clamping the span size to the remaining available data if `hs.ullOffset + hs.ullSize` extends past the end (or returning an empty `SpanByte` if `hs.ullOffset` is out of bounds).  
When `HEXDATA::fMutable` is `true`, **HexCtrl** may modify bytes directly through the returned `SpanByte` before invoking [`OnHexSetData`](#ihexvirtdataonhexsetdata).

#### [](#)IHexVirtData::OnHexSetData
```cpp
virtual void OnHexSetData(HWND hWnd, HEXSPAN hs, SpanCByte spnData);
```
Called in mutable mode (`HEXDATA::fMutable == true`) after **HexCtrl** overwrites bytes in the range described by `hs`.  
Use this notification to flush dirty cache pages back to disk, a remote target, or an underlying device. If your [`OnHexGetData`](#ihexvirtdataonhexgetdata) implementation returns a span directly into an in-memory container, the bytes are already updated in place and no extra work is required.

#### [](#)IHexVirtData::OnHexInsertData
```cpp
[[nodiscard]] virtual auto OnHexInsertData(HWND hWnd, std::uint64_t u64Offset, SpanCByte spnData) -> std::optional<std::uint64_t>;
```
Called when bytes are inserted in resizable mode (`HEXDATA::fMutable == true` and `HEXDATA::fResizable == true`) - either via [`InsertData`](#insertdata), typing/pasting in `INS` mode, or undoing a deletion.  
The `u64Offset` is the zero-based insertion point in the range `[0 .. DataSize]` (`u64Offset == DataSize` appends at **EOF**), and `spnData` contains the raw bytes to insert.  
Return the **new total data size** in bytes on success, or `std::nullopt` to reject the insertion.

#### [](#)IHexVirtData::OnHexDeleteData
```cpp
[[nodiscard]] virtual auto OnHexDeleteData(HWND hWnd, HEXSPAN hs) -> std::optional<std::uint64_t>;
```
Called when a byte range is deleted in resizable mode (`HEXDATA::fMutable == true` and `HEXDATA::fResizable == true`) - either via [`DeleteData`](#deletedata), pressing `Delete`/`Backspace` in `INS` mode, or undoing an insertion.  
The `hs` specifies the starting offset (`hs.ullOffset`) and byte count (`hs.ullSize`) to remove.  
Return the **new total data size** in bytes on success, or `std::nullopt` to reject the deletion.

#### [](#)IHexVirtData::OnHexMapFlatToVirtual / OnHexMapVirtualToFlat
```cpp
[[nodiscard]] virtual auto OnHexMapFlatToVirtual(HWND hWnd, std::uint64_t u64OffsetFlat) -> std::optional<std::uint64_t>;
[[nodiscard]] virtual auto OnHexMapVirtualToFlat(HWND hWnd, std::uint64_t u64OffsetVirt) -> std::optional<std::uint64_t>;
```
Internally, **HexCtrl** works with zero-based, flat byte offsets. For example, a 1 MB buffer always uses offsets in the `[0-1'048'575]` range inside the control.  
However, the real addresses shown to the user may differ—such as process memory regions mapped by the OS to arbitrary 64-bit virtual addresses (e.g., **0x7FF96BA622C0**).  
`OnHexMapFlatToVirtual` translates a flat offset into its corresponding virtual address for display, while `OnHexMapVirtualToFlat` maps a virtual address back to a flat offset (or returns `std::nullopt` if the offset is unmapped). Both methods default to returning the input offset unchanged.

> [!NOTE] 
> Examples of all above methods and how they could be implemented can be found in the `CHexVirtHandler` class, inside the `HexCtrl\VS Projects\MFC Dialog\MFC Dialog.vcxproj` project.

## [](#)Enums

### [](#)EHexCmd
Enum of commands that can be executed within **HexCtrl**.

### [](#)EHexDataType
Enum of the data type used in the [`HEXMODIFY`](#hexmodify) struct with the `EHexModifyMode::MODIFY_OPERATION` mode.

### [](#)EHexDlgItem
Enum of all **HexCtrl**'s internal dialogs' items. Used in the [`GetDlgItemHandle`](#getdlgitemhandle).

### [](#)EHexMenuItem
Enum of all **HexCtrl**'s menu items.

### [](#)EHexModifyMode
Enum of the data modification modes, used in [`HEXMODIFY`](#hexmodify).

### [](#)EHexOperMode
Enum of the data operation modes, used in [`HEXMODIFY`](#hexmodify) when the `HEXMODIFY::eModifyMode` equals to `MODIFY_OPERATION`.

### [](#)EHexWnd
Enum of all **HexCtrl**'s internal windows, used in the [`GetWndHandle`](#getwndhandle) method. 

## [](#)Notification Messages
During its work the **HexCtrl** sends notification messages to its parent window through **[WM_NOTIFY](https://docs.microsoft.com/en-us/windows/win32/controls/wm-notify)** mechanism.  
The `LPARAM` of the `WM_NOTIFY` message contains a pointer to the **[NMHDR](https://docs.microsoft.com/en-us/windows/win32/api/winuser/ns-winuser-nmhdr)** standard Windows struct. Depending on the notification message `LPARAM` can then be casted to a pointer to another struct, see the messages description for details.

### [](#)HEXCTRL_MSG_BKMCLICK
Sent if a bookmark is clicked, `LPARAM` contains a pointer to the [`HEXBKMINFO`](#hexbkminfo) struct.

### [](#)HEXCTRL_MSG_CONTEXTMENU
Sent when a context menu is about to be displayed, `LPARAM` contains a pointer to the [`HEXMENUINFO`](#hexmenuinfo) struct. You can disable menu showing-up by setting the `PHEXMENUINFO->fShow` flag to `false` in response to this message.

### [](#)HEXCTRL_MSG_DESTROY
Sent to indicate that the **HexCtrl**'s window is about to be destroyed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGBKMMGR
Sent to indicate that the **Bookmark Manager** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGCODEPAGE
Sent to indicate that the **Codepage** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGDATAINTERP
Sent to indicate that the **Data interpreter** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGGOTO
Sent to indicate that the **Go to** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGMODIFY
Sent to indicate that the **Modify Data** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGSEARCH
Sent to indicate that the **Search** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_DLGTEMPLMGR
Sent to indicate that the **Template Manager** dialog is about to be displayed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_MENUCLICK
Sent when a user-defined custom menu has been clicked, `LPARAM` contains a pointer to the [`HEXMENUINFO`](#hexmenuinfo) struct.

### [](#)HEXCTRL_MSG_SETCAPACITY
Sent when the capacity has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETCARET
Sent when the caret position has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETCODEPAGE
Sent when the codepage of the text area has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETDATA
Sent to indicate that the data has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETDATASIZE
Sent when the data size has changed due to a virtual insert or delete operation, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETFONT
Sent when font has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETGROUPSIZE
Sent when the data grouping size has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETOFFSETMODE
Sent when offset mode has changed, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_SETSELECTION
Sent when a selection has been made, `LPARAM` contains a pointer to the `NMHDR` struct.

### [](#)HEXCTRL_MSG_TEMPL_LIMIT
This message is sent when applying a template which has a `limit` field with the `onbeyond` property set to `ask`, and the actual data in the **HexCtrl** is beyond the limit (larger or smaller). The `LPARAM` contains a pointer to the [`HEXTEMPLATELIMIT`](#hextemplatelimit) struct.

## [](#)Licensing
This software is available under **"The HexCtrl License"**, it is free for any **NON-COMMERCIAL** use.  
See the [LICENSE](https://github.com/jovibor/HexCtrl/blob/master/LICENSE) file.