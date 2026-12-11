1. turmass-wan-ns-exchange是ns的交换服务，提供ns的数据交换功能。
2. turmass-wan-monitor-exchange是ns交换服务的监控服务，一旦交换服务宕机及时叫起。
3. turmass-wan-ns-manager是ns的管理服务，提供ns的数据管理功能。
4. turmass-wan-monitor-manager是ns管理服务的监控服务，一旦管理服务宕机及时叫起。

启动时运行命令：
docker restart $(docker ps -a -q)
chmod 777 -R *
nohup ./turmass-wan-monitor-exchange > ns-exchange-`date +%Y%m%d`.log 2>&1 & 
nohup ./turmass-wan-monitor-manager > ns-manager-`date +%Y%m%d`.log 2>&1 &
