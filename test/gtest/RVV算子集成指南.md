# RVV算子集成指南

## 概述

为了将新的RVV算子集成到libjpeg-turbo中，除了实现RVV代码外，还需要在以下位置进行修改：

## 需要修改的文件和位置

### 1. Reduced-size IDCT (idct_2x2 和 idct_4x4)

#### 1.1 函数声明 (`simd/jsimd.h`)

**位置**: 约第793-805行附近

需要在RVV部分添加函数声明：

```c
// 查找现有的 Neon 声明
EXTERN(void) jsimd_idct_2x2_neon(...);
EXTERN(void) jsimd_idct_4x4_neon(...);

// 添加RVV声明
EXTERN(void) jsimd_idct_2x2_rvv
  (void *dct_table, JCOEFPTR coef_block, JSAMPARRAY output_buf,
   JDIMENSION output_col);
EXTERN(void) jsimd_idct_4x4_rvv
  (void *dct_table, JCOEFPTR coef_block, JSAMPARRAY output_buf,
   JDIMENSION output_col);
```

#### 1.2 分发函数 (`simd/jsimd.c`)

**位置**: 约第1521-1613行

在 `jsimd_set_idct_2x2` 和 `jsimd_set_idct_4x4` 函数中添加RISC-V分支：

```c
HIDDEN unsigned int
jsimd_set_idct_2x2(j_decompress_ptr cinfo)
{
  // ... 现有的检查和代码 ...
  
#elif SIMD_ARCHITECTURE == RISCV64
  if (cinfo->master->simd_support & JSIMD_RVV) {
    cinfo->idct->idct_2x2_simd = jsimd_idct_2x2_rvv;
    return JSIMD_RVV;
  }
#endif

  return JSIMD_NONE;
}

HIDDEN unsigned int
jsimd_set_idct_4x4(j_decompress_ptr cinfo)
{
  // ... 现有的检查和代码 ...
  
#elif SIMD_ARCHITECTURE == RISCV64
  if (cinfo->master->simd_support & JSIMD_RVV) {
    cinfo->idct->idct_4x4_simd = jsimd_idct_4x4_rvv;
    return JSIMD_RVV;
  }
#endif

  return JSIMD_NONE;
}
```

#### 1.3 编译配置 (`simd/CMakeLists.txt`)

**位置**: 约第521-526行

将新的RVV源文件添加到 `SIMD_SOURCES` 列表：

```cmake
set(SIMD_SOURCES rvv/jccolor-rvv.c rvv/jcgray-rvv.c
  rvv/jcsample-rvv.c rvv/jdcolor-rvv.c
  rvv/jdmerge-rvv.c rvv/jdsample-rvv.c
  rvv/jfdctfst-rvv.c rvv/jfdctint-rvv.c
  rvv/jidctfst-rvv.c rvv/jidctint-rvv.c
  rvv/jquanti-rvv.c
  rvv/jidctred-rvv.c)  # 添加这一行（如果新文件命名为 jidctred-rvv.c）
```

### 2. Huffman Block Encoding (huff_encode_one_block)

#### 2.1 函数声明 (`simd/jsimd.h`)

**位置**: 约第815-824行附近

需要在RVV部分添加函数声明：

```c
// 查找现有的 Neon 声明
EXTERN(JOCTET *) jsimd_huff_encode_one_block_neon(...);

// 添加RVV声明
EXTERN(JOCTET *) jsimd_huff_encode_one_block_rvv
  (void *state, JOCTET *buffer, JCOEFPTR block, int last_dc_val, void *dctbl,
   void *actbl);
```

#### 2.2 分发函数 (`simd/jsimd.c`)

**位置**: 约第1677-1704行

在 `jsimd_set_huff_encode_one_block` 函数中添加RISC-V分支：

```c
HIDDEN unsigned int
jsimd_set_huff_encode_one_block(j_compress_ptr cinfo)
{
  init_simd((j_common_ptr)cinfo);

  if (sizeof(JCOEF) != 2)
    return JSIMD_NONE;
  if (!cinfo->entropy)
    return JSIMD_NONE;

#elif SIMD_ARCHITECTURE == ARM64 || SIMD_ARCHITECTURE == ARM
  if (cinfo->master->simd_support & JSIMD_NEON &&
      cinfo->master->simd_huffman) {
    cinfo->entropy->huff_encode_one_block_simd =
      jsimd_huff_encode_one_block_neon;
    return JSIMD_NEON;
  }
#elif SIMD_ARCHITECTURE == RISCV64
  if (cinfo->master->simd_support & JSIMD_RVV &&
      cinfo->master->simd_huffman) {
    cinfo->entropy->huff_encode_one_block_simd =
      jsimd_huff_encode_one_block_rvv;
    return JSIMD_RVV;
  }
#endif

  return JSIMD_NONE;
}
```

#### 2.3 编译配置 (`simd/CMakeLists.txt`)

**位置**: 约第521-526行

将新的RVV源文件添加到 `SIMD_SOURCES` 列表：

```cmake
set(SIMD_SOURCES rvv/jccolor-rvv.c rvv/jcgray-rvv.c
  rvv/jcsample-rvv.c rvv/jdcolor-rvv.c
  rvv/jdmerge-rvv.c rvv/jdsample-rvv.c
  rvv/jfdctfst-rvv.c rvv/jfdctint-rvv.c
  rvv/jidctfst-rvv.c rvv/jidctint-rvv.c
  rvv/jquanti-rvv.c
  rvv/jchuff-rvv.c)  # 添加这一行（如果新文件命名为 jchuff-rvv.c）
```

### 3. Progressive Huffman AC Prepare

#### 3.1 函数声明 (`simd/jsimd.h`)

**位置**: 约第827-841行附近

需要在RVV部分添加函数声明：

```c
// 查找现有的 Neon 声明
EXTERN(void) jsimd_encode_mcu_AC_first_prepare_neon(...);
EXTERN(int) jsimd_encode_mcu_AC_refine_prepare_neon(...);

// 添加RVV声明
EXTERN(void) jsimd_encode_mcu_AC_first_prepare_rvv
  (const JCOEF *block, const int *jpeg_natural_order_start, int Sl, int Al,
   UJCOEF *values, size_t *zerobits);
EXTERN(int) jsimd_encode_mcu_AC_refine_prepare_rvv
  (const JCOEF *block, const int *jpeg_natural_order_start, int Sl, int Al,
   UJCOEF *absvalues, size_t *bits);
```

#### 3.2 分发函数 (`simd/jsimd.c`)

**位置**: 约第1707-1760行

在 `jsimd_set_encode_mcu_AC_first_prepare` 和 `jsimd_set_encode_mcu_AC_refine_prepare` 函数中添加RISC-V分支：

```c
HIDDEN unsigned int
jsimd_set_encode_mcu_AC_first_prepare(j_compress_ptr cinfo,
                                      void **prepare_ptr)
{
  init_simd((j_common_ptr)cinfo);

  if (sizeof(JCOEF) != 2)
    return JSIMD_NONE;

#elif SIMD_ARCHITECTURE == ARM64 || SIMD_ARCHITECTURE == ARM
  if (cinfo->master->simd_support & JSIMD_NEON) {
    *prepare_ptr = jsimd_encode_mcu_AC_first_prepare_neon;
    return JSIMD_NEON;
  }
#elif SIMD_ARCHITECTURE == RISCV64
  if (cinfo->master->simd_support & JSIMD_RVV) {
    *prepare_ptr = jsimd_encode_mcu_AC_first_prepare_rvv;
    return JSIMD_RVV;
  }
#endif

  return JSIMD_NONE;
}

HIDDEN unsigned int
jsimd_set_encode_mcu_AC_refine_prepare(j_compress_ptr cinfo,
                                       void **prepare_ptr)
{
  init_simd((j_common_ptr)cinfo);

  if (sizeof(JCOEF) != 2)
    return JSIMD_NONE;

#elif SIMD_ARCHITECTURE == ARM64 || SIMD_ARCHITECTURE == ARM
  if (cinfo->master->simd_support & JSIMD_NEON) {
    *prepare_ptr = jsimd_encode_mcu_AC_refine_prepare_neon;
    return JSIMD_NEON;
  }
#elif SIMD_ARCHITECTURE == RISCV64
  if (cinfo->master->simd_support & JSIMD_RVV) {
    *prepare_ptr = jsimd_encode_mcu_AC_refine_prepare_rvv;
    return JSIMD_RVV;
  }
#endif

  return JSIMD_NONE;
}
```

#### 3.3 编译配置 (`simd/CMakeLists.txt`)

**位置**: 约第521-526行

将新的RVV源文件添加到 `SIMD_SOURCES` 列表：

```cmake
set(SIMD_SOURCES rvv/jccolor-rvv.c rvv/jcgray-rvv.c
  rvv/jcsample-rvv.c rvv/jdcolor-rvv.c
  rvv/jdmerge-rvv.c rvv/jdsample-rvv.c
  rvv/jfdctfst-rvv.c rvv/jfdctint-rvv.c
  rvv/jidctfst-rvv.c rvv/jidctint-rvv.c
  rvv/jquanti-rvv.c
  rvv/jcphuff-rvv.c)  # 添加这一行（如果新文件命名为 jcphuff-rvv.c）
```

## 总结

为了集成三个新的RVV算子，需要修改以下文件：

1. **simd/jsimd.h** - 添加函数声明（3个位置）
2. **simd/jsimd.c** - 在分发函数中添加RISC-V分支（5个位置）
3. **simd/CMakeLists.txt** - 添加源文件到编译列表（可能需要1-3个文件）

### 具体修改点：

1. **Reduced-size IDCT**:
   - `simd/jsimd.h`: 添加 `jsimd_idct_2x2_rvv` 和 `jsimd_idct_4x4_rvv` 声明
   - `simd/jsimd.c`: 在 `jsimd_set_idct_2x2` 和 `jsimd_set_idct_4x4` 中添加RVV分支
   - `simd/CMakeLists.txt`: 添加 `rvv/jidctred-rvv.c` (或类似文件名)

2. **Huffman Block Encoding**:
   - `simd/jsimd.h`: 添加 `jsimd_huff_encode_one_block_rvv` 声明
   - `simd/jsimd.c`: 在 `jsimd_set_huff_encode_one_block` 中添加RVV分支
   - `simd/CMakeLists.txt`: 添加 `rvv/jchuff-rvv.c` (或类似文件名)

3. **Progressive Huffman AC Prepare**:
   - `simd/jsimd.h`: 添加 `jsimd_encode_mcu_AC_first_prepare_rvv` 和 `jsimd_encode_mcu_AC_refine_prepare_rvv` 声明
   - `simd/jsimd.c`: 在 `jsimd_set_encode_mcu_AC_first_prepare` 和 `jsimd_set_encode_mcu_AC_refine_prepare` 中添加RVV分支
   - `simd/CMakeLists.txt`: 添加 `rvv/jcphuff-rvv.c` (或类似文件名)

## 注意事项

1. **函数签名必须完全匹配**: 确保RVV实现的函数签名与声明完全一致
2. **检查条件**: 确保在RVV分支中添加了必要的条件检查（如 `simd_huffman` 标志）
3. **返回值**: 分发函数应返回 `JSIMD_RVV` 如果成功，`JSIMD_NONE` 如果失败
4. **编译标志**: 确保新的源文件使用正确的编译标志（`-march=rv64gcv`）

## 验证

完成修改后，可以通过以下方式验证：

1. 编译库时确认新文件被包含
2. 运行测试用例验证功能正确性
3. 检查 SIMD 函数指针是否正确设置
