# MSCGEngine3 - Vulkan图形引擎项目

## 项目结构说明

### Visual Studio解决方案和项目的关系

- **解决方案（Solution）**: 对应根目录的 `CMakeList.txt`，是整个项目的容器
- **项目（Project）**: 对应各个子目录的 `CMakeLists.txt`，每个项目生成一个可执行文件

### 目录结构

```
MSCGEngine3/                    # 解决方案根目录
├── CMakeList.txt              # 解决方案级别的CMake配置
├── CMake/                     # 公共CMake宏和配置
│   └── CommonMacros.txt       # 公共宏定义
├── Chapter01/                 # 第一章
│   ├── CMakeLists.txt         # Chapter01的CMake配置
│   └── Sample01/              # 示例01
│       ├── CMakeLists.txt     # Sample01的CMake配置
│       └── src/               # 源代码目录
│           └── main.cpp       # 主程序文件
├── Ch1_Sample1/               # 原有的示例项目
│   ├── CMakeLists.txt
│   └── Ch1_Sample1.cpp
└── bin/                       # 输出目录（自动生成）
```

### CMake配置说明

#### 解决方案级别 (根目录 CMakeList.txt)
- 设置全局配置（C++标准、输出目录等）
- 包含公共宏定义
- 添加所有子项目
- 配置第三方依赖

#### 项目级别 (各子目录 CMakeLists.txt)
- 使用 `SETUP_APP` 宏快速配置项目
- 自动扫描 `src/` 目录下的源文件
- 设置项目特定的配置

### 构建说明

1. 使用CMake生成项目文件：
   ```bash
   mkdir build
   cd build
   cmake ..
   ```

2. 在Visual Studio中打开生成的解决方案文件

3. 构建所有项目或单独构建某个项目

### 添加新项目

1. 创建新的Chapter目录（如 `Chapter02`）
2. 在Chapter目录下创建 `CMakeLists.txt`
3. 创建Sample目录和相应的 `CMakeLists.txt`
4. 在根目录的 `CMakeList.txt` 中添加 `add_subdirectory(Chapter02)`
