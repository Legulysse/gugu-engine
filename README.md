# gugu::Engine 0.9.0-post
[![License: Zlib](https://img.shields.io/badge/License-Zlib-lightgrey.svg)](https://opensource.org/licenses/Zlib)
![No AI](https://img.shields.io/badge/No%20AI-gray)

![gugu::Engine Logo Title](./Docs/Logos/Gugu-logo-title.png)

A minimalist 2D game engine, written in C++, mainly based on SFML, ImGui, and PugiXml.

Author : Legulysse  
Contributors : Panda, Diccy, Amitsouko

## Docs

- [Changelog](./Docs/ProjectHistory.md) (French)  
- [Features](./Docs/Features.md)  
- [Console Commands](./Docs/Commands.md)  

## Quick Overview

### Setup

The project makefiles are generated through Premake.  

You can use /Tools/Build.py to spawn a little prompt with a menu to select your target (visual studio, gnu makefile, etc).  
Alternatively, you can use /Tools/Build_vs2019.bat to generate the visual2019 build files directly, without using python.  
The generated project files will be available in /Dev/Build.  

### Engine

You can find the engine code itself in /Dev/SourcesEngine.  
It's mostly made of c++ classes, with an additionnal python script (DatasheetBindingTool) used to generate xml binding code for the datasheet system.  

### Demos

You can find several little demos in /Dev/SourcesDemos.  
Those demos are very small unit cases, showing individual engine systems at work.  
Once compiled, most of them will run in /Version/DemoTests.  

The demo Game is a bit bigger, and is aimed to become a sample of a fully functional mini roguelike, to show all of the engine systems working together.  
This demo will run in /Version/DemoGame.  

![Demo Screenshot](./Docs/Pictures/DemoGame_03.png)

### Editor

You can find the editor in /Tools/GuguEditor.  
Its sources can be found in /Dev/SourcesEditor and /Dev/SourcesEditorApp.  
The editor allows the edition of gameplay datasheets, imagesets, animsets, and particle effects.  

![Editor Screenshot](./Docs/Pictures/Editor_02.png)

## Dependencies

| Name | Version | Usage |
|---|---|---|
| [SFML](https://github.com/SFML/SFML) |  3.0.2 | Engine |
| [PugiXml](https://github.com/zeux/pugixml) | 1.14 | Engine |
| [Dear ImGui](https://github.com/ocornut/imgui) | 1.91.6-docking | Editor |
| [ImGui-SFML](https://github.com/SFML/imgui-sfml) | 3.0 | ImGui integration |
| [Premake](https://github.com/premake/premake-core) | 5.0.0-beta3 | Build scripts |
| [Python](https://www.python.org/) | 3.x | Build and utility scripts |

## Additional notes

Back in 2008-2009, the early stages of this engine were inspired by the CEGUI project : [Crazy Eddie's GUI](https://github.com/cegui/cegui)  
More specifically, this includes the naming of Element and ImageSet classes, and the concept of UDim (relative coordinate + absolute offset), that I mostly use through my UDim2 class.
