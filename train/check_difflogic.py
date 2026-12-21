import torch
from difflogic import LogicLayer, GroupSum
net = torch.nn.Sequential(
    LogicLayer(64, 128, implementation="cuda"),
    LogicLayer(128, 128, implementation="cuda"),
    GroupSum(k=2, tau=8),
).cuda()
x = torch.randint(0, 2, (32, 64), device="cuda").float()
print(net(x).shape)
