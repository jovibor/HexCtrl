# HexCtrl Templates

[← Back to README](../README.md) | [API Reference](API.md)

![](img/HexCtrl_Templates.jpg)  
**HexCtrl**'s templates is a powerful system of a data structures' description with a simple `.json` file. These files can be loaded through the **HexControl**'s internal template manager, or through the [API](API.md#ihextemplates).  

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

## Top-Level Properties
Every template `.json` file contains the following properties:  
- **TemplateName** [mandatory, string] - the name of the template
- **Data** [mandatory, object] - main object that contains all template field's information
- **CustomTypes** [optional, array] - array of a user defined types, that can be then referenced in the **type** property of the **Fields**

**CustomTypes** objects are the same as **Fields** objects, the only difference is the **TypeName** property which **Fields** objects don't have.  

Every **Data** or **CustomType** object contains **Fields** property with actual struct members.  

## Fields Properties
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

For available templates check the [`Templates`](/Templates/) directory.