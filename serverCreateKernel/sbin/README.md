# myServer
myQQ中的服务器部分，部署在ubuntu上，数据库使用PostgreSQL


## 项目命名规则

* 内部函数使用 static , 使用 子模块_功能 命名 pkt_InitFuncation
* 外部函数使用 , 使用小写 模块_子模块_功能 命名 ser_pkt_InitFuncation
* 外部接口使用 , 使用大写 模块_子模块_功能 命名 SER_PKT_InitFuncation

* 局部变量以 变量类型开头。 
  包含 UINT ui、USHORT us、UINT64 ui、UCHAR uc、struct st、BOOL b、字符串 sz。
* 全局变量以 g_开头，其他地方与局部变量一致。

