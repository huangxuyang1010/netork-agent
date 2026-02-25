# OkHttp 网络库主要特性调研报告

## 1. HTTP/HTTPS支持

- **完整HTTP协议支持**: 遵循现代HTTP规范(RFC 9110, 9111, 9112, 9113)
- **HTTPS支持**: 支持TLS 1.3、ALPN、证书 pinning
- **连接规格**: 提供RESTRICTED_TLS、MODERN_TLS、COMPATIBLE_TLS、CLEARTEXT四种连接规格
- **平台TLS实现**: 使用平台内置TLS实现，Java平台还支持Conscrypt

## 2. 连接管理（连接池、连接复用）

- **ConnectionPool**: 自动复用HTTP/1.x连接和HTTP/2多路复用连接
- **地址共享**: 相同地址(Host+端口+HTTPS设置)的请求共享底层TCP socket连接
- **连接池管理**: 连接在空闲一段时间后被回收
- **Fast Fallback**: 支持Happy Eyeballs(RFC 6555)，并发尝试多个IP连接

## 3. 请求/响应拦截器

- **两种拦截器**: Application Interceptor(应用拦截器)和Network Interceptor(网络拦截器)
- **应用拦截器**:
  - 不必处理中间响应(重定向/重试)
  - 即使从缓存返回也会调用一次
  - 可以短路不调用chain.proceed()
  - 可以调整超时
- **网络拦截器**:
  - 能处理中间响应
  - 缓存短接网络时不会调用
  - 可访问Connection对象

## 4. 缓存机制

- **HTTP缓存**: 基于RFC 9111实现可选缓存(默认关闭)
- **缓存配置**: 通过Cache类配置缓存目录和大小限制
- **条件GET**: 缓存不新鲜时执行条件GET更新
- **缓存控制**: 支持CacheControl.FORCE_NETWORK和CacheControl.FORCE_CACHE

## 5. 超时配置

- **四种超时**:
  - connectTimeout: 连接超时
  - writeTimeout: 写入超时
  - readTimeout: 读取超时
  - callTimeout: 整个调用超时
- **Per-call配置**: 可通过newBuilder()为单个请求配置不同超时

## 6. 重试机制

- **自动重试**: 连接失败时自动选择其他路由重试
- **连接池复用失败**: 池化连接过期断开时会重试
- **DNS failover**: 首个IP连接失败时尝试备用IP(IPv4/IPv6)
- **认证重试**: Authenticator可提供凭证重试

## 7. 请求取消

- **Call.cancel()**: 可在任何线程取消正在进行的请求
- **取消影响**: 正在写入请求体或读取响应体时抛出IOException
- **同步/异步**: 同步和异步调用都可以取消

## 8. 并发管理

- **Dispatcher**: 异步调度的调度器
- **并发限制**:
  - 默认每个主机最多5个并发请求
  - 默认全局最多64个并发请求
- **同步调用**: 由调用方自行管理线程和并发数量

## 9. WebSocket支持

- **生命周期状态**: Connecting → Open → Closing → Closed
- **消息发送**: 支持文本和二进制消息
- **关闭握手**: 支持优雅关闭(code + reason)
- **队列大小**: 可查看待发送消息大小

## 10. HTTP/2支持

- **多路复用**: 同一主机的所有请求共享socket
- **ALPN**: 通过ALPN协商HTTP/2
- **Server Push**: 支持服务端推送
- **头部压缩**: 使用HPACK算法

## 11. 代理支持

- **ProxySelector**: 支持系统代理设置
- **HTTP代理**: 支持HTTP代理(HTTPS可通过CONNECT隧道)
- **认证**: 支持代理认证

## 12. 证书处理/HTTPS配置

- **证书 pinning**: 通过CertificatePinner限制可信证书
- **自定义信任**: 可替换系统证书颁发机构
- **SSL Socket Factory**: 可自定义sslSocketFactory和TrustManager
- **TLS配置**: 可自定义TLS版本和密码套件

## 13. 请求重定向处理

- **自动跟随**: 自动跟随30x重定向
- **最大跳转数**: 自动限制重定向次数
- **跟随策略**: 可通过拦截器自定义重定向行为

## 14. 响应压缩

- **透明GZIP**: 自动添加Accept-Encoding: gzip
- **自动解压**: 自动解压响应体并移除对应头部
- **其他压缩**: 还支持Brotli(okhttp-brotli)和Zstd(okhttp-zstd)

## 15. Cookie管理

- **自动Cookie**: 自动添加Cookie头
- **Java Net CookieJar**: 提供okhttp-java-net-cookiejar模块
- **自定义实现**: 可实现CookieJar接口自定义Cookie策略

## 16. 同步/异步请求

- **同步**: execute()方法阻塞直到响应可读
- **异步**: enqueue(Callback)方法在另一线程回调
- **回调线程**: 响应头就绪时回调，读取响应体可能仍会阻塞

## 17. 生命周期绑定（Android）

- **Activity/Fragment绑定**: 需要手动配合生命周期
- **OkHttpClient单例**: 建议全局共享一个OkHttpClient实例
- **Android 5.0+**: 支持Android 5.0+(API 21+)
- **AndroidX Startup**: 使用AndroidX Startup自动初始化
- **手动初始化**: 可禁用自动初始化手动调用OkHttp.initialize()

---

## OkHttp与CPR对比分析

| 特性 | OkHttp (Java/Kotlin) | CPR (C++) | 说明 |
|------|---------------------|-----------|------|
| HTTP/HTTPS | 完整支持 | 完整支持 | CPR基于libcurl |
| 连接池 | ConnectionPool | 有限支持 | CPR复用curl easy handle |
| 拦截器 | 强大拦截器机制 | 不支持 | 需自行扩展 |
| HTTP/2 | 原生支持 | 有限支持 | 需libcurl支持 |
| WebSocket | 原生支持 | 需扩展 | CPR无原生支持 |
| 缓存 | HTTP缓存 | 有限支持 | 需自行实现 |
| 证书 pinning | 支持 | 支持 | CPR通过curl配置 |
| 异步/同步 | 都支持 | 都支持 | CPR支持同步/异步 |
| 重试 | 自动重试 | 需自行实现 | 需包装层 |
| 超时 | 细粒度控制 | 粗粒度控制 | CPR支持超时设置 |

---

## CPR封装设计目标

基于OkHttp的特性分析，设计以下CPR封装网络库：

1. **OkHttpClient类**: 全局客户端，类似于OkHttpClient
2. **Request/Response类**: 请求和响应封装
3. **Call类**: 请求执行单元
4. **拦截器机制**: 请求/响应拦截器
5. **连接池管理**: 简单的连接池
6. **超时管理**: 细粒度超时控制
7. **重试机制**: 自动重试逻辑
8. **缓存接口**: 缓存框架
9. **代理支持**: 代理配置
10. **SSL配置**: 证书和TLS配置

---

## 多进程Cookie共享方案设计

### 需求背景
在多进程应用场景中（如Android主进程+Worker进程，或桌面应用的多进程架构），各进程需要共享登录态（Session Cookie），避免用户重复登录。

### 现有实现分析

当前 `NetworkClient` 中的Cookie管理：
```cpp
std::map<std::string, std::string> cookies_;  // 内存存储，仅限单进程
```

局限性：
- 仅支持单进程内存存储
- 进程退出后Cookie丢失
- 多进程间无法共享

---

### 方案设计

#### 方案一：文件持久化 + 文件锁（推荐）

**核心思路**：使用文件存储Cookie，辅以文件锁保证多进程安全。

```
/data/data/<package>/shared_cookies.txt  (Netscape格式)
```

**Netscape Cookie文件格式**：
```
# Netscape HTTP Cookie File
.domain.com/	TRUE		TRUE	0	session_id	abc123
```

**实现要点**：
- `CookieJar` 接口抽象（兼容Java风格）
- `FileCookieStore` 类实现文件持久化
- `fcntl/flock` 文件锁防止并发冲突
- 定期同步或变更时写回

**优点**：
- 实现简单
- 兼容性好（浏览器格式）
- 进程独立读写

**缺点**：
- 文件IO有延迟
- 需要处理锁竞争

---

#### 方案二：共享内存 + 信号量

**核心思路**：使用 `shm_open` + `semaphore` 构建共享内存区域。

```
共享内存段: /network_cookie_shm
信号量:     /network_cookie_sem
```

**优点**：
- 读写速度快
- 实时同步

**缺点**：
- 需要处理进程生命周期（创建/销毁）
- 共享内存大小受限
- 实现复杂

---

#### 方案三：Cookie服务进程（最完善）

**核心思路**：独立Cookie服务进程，所有网络请求通过IPC与其通信。

```
[进程A] --> Unix Domain Socket --> [Cookie服务进程] <-- 文件
[进程B] --> Unix Domain Socket -----^
```

**优点**：
- 统一管理，一致性好
- 支持推送更新
- 可扩展缓存策略

**缺点**：
- 需维护服务进程
- IPC开销
- 复杂度高

---

### 推荐方案

**采用方案一（文件持久化）+ 扩展接口**

```cpp
// 抽象Cookie存储接口
class CookieStore {
public:
    virtual ~CookieStore() = default;
    virtual std::vector<Cookie> getCookies() = 0;
    virtual void setCookies(const std::vector<Cookie>& cookies) = 0;
    virtual void clearCookies() = 0;
};

// 内存Cookie存储（当前实现）
class MemoryCookieStore : public CookieStore { ... };

// 文件Cookie存储（新增）
class FileCookieStore : public CookieStore {
public:
    FileCookieStore(const std::string& path);
    
private:
    std::string filePath_;
    std::mutex fileMutex_;
};

// Cookie模型
struct Cookie {
    std::string name;
    std::string value;
    std::string domain;
    std::string path;
    int64_t expiresAt;  // Unix timestamp
    bool secure;
    bool httpOnly;
};
```

**API扩展**：
```cpp
NetworkClient& cookieStore(CookieStore* store);
NetworkClient& loadCookies();   // 从存储加载
NetworkClient& saveCookies();  // 保存到存储
```

---

### 实施计划

1. **Phase 1 - 基础接口**：
   - 定义 `Cookie` 和 `CookieStore` 接口
   - 实现 `FileCookieStore`

2. **Phase 2 - 线程安全**：
   - 添加文件锁
   - 实现读写锁优化

3. **Phase 3 - 高级特性**：
   - Cookie过期自动清理
   - 变更通知机制
   - 支持与CPR库集成
