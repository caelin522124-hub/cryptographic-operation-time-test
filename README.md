# Cryptographic Operation Time Test

使用项目内的 Classic MIRACL 库，在 Windows x64 上单线程测量 8 项密码学基本运算的平均耗时。

- G0（secp256k1）标量乘法和点加法
- G1（Type-1 超奇异曲线）标量乘法、点加法及 SHA-256 哈希到点
- GT 乘法、模 q 求逆、Type-1 Tate 双线性配对

## 构建与运行

在项目根目录用 Visual Studio 2022 的开发者 PowerShell 执行以下命令。需要 CMake 3.20 或更新版本。

```powershell
cmake -S . -B build -G "Visual Studio 17 2022" -A x64
cmake --build build --config Release
& ".\build\Release\Cryptographic Operation Time Test.exe"
```

默认每项运算执行 10,000 次。程序在终端显示测试环境与实测均值，并保存 [实测结果 CSV](results/result.csv)。均值为总计时除以执行次数，单位为毫秒。参数准备、运算自检和结果输出均在计时区间外。

追加 `--quick` 可执行每项 10 次的快速验证，结果只显示在终端。正式测试完成之后更新 `results/result.csv`，中断时可在 `results/result.<进程号>.partial.csv` 查看已完成的项目。

## 开源许可证

本项目采用 [GNU Affero General Public License v3 或更高版本（AGPL-3.0-or-later）](LICENSE)。随附的 [Classic MIRACL](external/MIRACL/README.md) 源码保留其原有版权和许可证声明。
