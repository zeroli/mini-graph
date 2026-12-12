# mini-graph

一个模仿 Boost Graph Library 的教学用 C++17 纯头文件图算法库。

- 设计与提交计划见 [docs/00-plan.md](docs/00-plan.md)
- 每个提交对应 `docs/` 下的一篇文档，按编号顺序阅读即可跟随引擎的搭建过程。

## 构建

```powershell
cmake -S . -B build -G Ninja
cmake --build build
ctest --test-dir build --output-on-failure
```
