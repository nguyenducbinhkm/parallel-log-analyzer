# Du lieu tong hop (synthetic)

Moi file trong thu muc nay do `loggen` sinh ra (du lieu TONG HOP, khong phai log that) bang `scripts/gen_datasets.ps1`.
File .log va .meta.json khong duoc commit; sinh lai bang lenh o cot 'Lenh' se ra file giong het (cung SHA-256).

Cap nhat: 2026-12-07 13:07 - loggen 0.1.0

| Ma | File | Lenh | Kich thuoc (byte) | SHA-256 |
|---|---|---|---|---|
| D1 | `synthetic_1e4_uniform_seed42.log` | `loggen --out data/synthetic_1e4_uniform_seed42.log --lines 10000 --dist uniform --seed 42` | 1059163 | `35d809101bce07369a5d91328e506f26549bcd7bd8cce369d80ac52891821954` |
| D2 | `synthetic_1e5_uniform_seed42.log` | `loggen --out data/synthetic_1e5_uniform_seed42.log --lines 100000 --dist uniform --seed 42` | 10615860 | `db0b389e627f56d9adfea1e8cc7826ebffb68577ca87b11df6f87d85ae66c404` |
| D3 | `synthetic_1e6_uniform_seed42.log` | `loggen --out data/synthetic_1e6_uniform_seed42.log --lines 1000000 --dist uniform --seed 42` | 106110659 | `bf650566f18d925f321df38b6b62ddba9030183ff1e2a64e11f2a32bb0bda46c` |
| D4 | `synthetic_1e7_uniform_seed42.log` | `loggen --out data/synthetic_1e7_uniform_seed42.log --lines 10000000 --dist uniform --seed 42` | 1060951314 | `fc1e3551a5e95f726cb31ca8852c6541a58716babcaffc934e45eaa968d88e00` |
| D5 | `synthetic_1e5_uniform_seed42_malformed.log` | `loggen --out data/synthetic_1e5_uniform_seed42_malformed.log --lines 100000 --dist uniform --seed 42 --malformed-rate 0.2 --blank-rate 0.05` | 8865684 | `11e5e7f08d21beec9047409872eb1bbaa6c85853f72f2ea4654a0a0e92f061bc` |
| D6 | `synthetic_1e5_uniform_seed42_crlf.log` | `loggen --out data/synthetic_1e5_uniform_seed42_crlf.log --lines 100000 --dist uniform --seed 42 --eol crlf` | 10715860 | `274655349b995c0081324ca3aa72530ed8767fccdc93139c4e1cabd27be94b83` |
| D7 | `synthetic_1e5_uniform_seed42_shuffled.log` | `loggen --out data/synthetic_1e5_uniform_seed42_shuffled.log --lines 100000 --dist uniform --seed 42 --order shuffled` | 10615860 | `babb7b7b28975e217700a3fd48b2808b80e34843b1cd3fdf7efdf4f4fe258860` |
| D8 | `synthetic_1e5_uniform_seed42_sorted.log` | `loggen --out data/synthetic_1e5_uniform_seed42_sorted.log --lines 100000 --dist uniform --seed 42 --order sorted` | 10611377 | `b274aee8a715cf2d0d894f69c6f423288cf93f040d281c94bd2f1efbaa441bbc` |
| D9 | `synthetic_1e5_uniform_seed42_fewkeys.log` | `loggen --out data/synthetic_1e5_uniform_seed42_fewkeys.log --lines 100000 --dist uniform --seed 42 --codes 5 --users 5 --sessions 5` | 10579884 | `031689990e404f53ad9c346064e26614ea6d09e5bf52469583de3cc21ea11953` |
| D10 | `synthetic_small_seed01.log` | `loggen --out data/synthetic_small_seed01.log --lines 147 --dist zipf --seed 1 --malformed-rate 0.1 --blank-rate 0.05` | 13252 | `86b4bbf5f8adaed8b089bed64e8780cd5025d3b8e94eff8afa2928032bd32010` |
| D10 | `synthetic_small_seed02.log` | `loggen --out data/synthetic_small_seed02.log --lines 244 --dist zipf --seed 2 --malformed-rate 0.1 --blank-rate 0.05` | 22824 | `c9148a2dd21db5894701013b211f669d073907a78a0c0055327cee94baa90ba6` |
| D10 | `synthetic_small_seed03.log` | `loggen --out data/synthetic_small_seed03.log --lines 341 --dist zipf --seed 3 --malformed-rate 0.1 --blank-rate 0.05` | 31744 | `006dc2d282a4f920351d38ee9bc9f4b873bc118f25d05c808e136ece3ee6b66f` |
| D10 | `synthetic_small_seed04.log` | `loggen --out data/synthetic_small_seed04.log --lines 438 --dist zipf --seed 4 --malformed-rate 0.1 --blank-rate 0.05` | 41758 | `991da3e050be6aaa6c9000db685fe71e578a8d90aa5869d64f2c6d6d7caf8c03` |
| D10 | `synthetic_small_seed05.log` | `loggen --out data/synthetic_small_seed05.log --lines 84 --dist zipf --seed 5 --malformed-rate 0.1 --blank-rate 0.05` | 8146 | `ffd368b26653af9496f86d8f67d2a736f893d538fe0e1240879c5100a2ed1cdc` |
| D10 | `synthetic_small_seed06.log` | `loggen --out data/synthetic_small_seed06.log --lines 181 --dist zipf --seed 6 --malformed-rate 0.1 --blank-rate 0.05` | 17850 | `4a9b4ddbf1b1a99934ead0a8cb15db0f8450a98d6b3faa01717667fb7a687d15` |
| D10 | `synthetic_small_seed07.log` | `loggen --out data/synthetic_small_seed07.log --lines 278 --dist zipf --seed 7 --malformed-rate 0.1 --blank-rate 0.05` | 26734 | `4b2faf1bbc9c764e5bf3db68ecaaab2fb77403571d80d03ec0ae6d7831f620d8` |
| D10 | `synthetic_small_seed08.log` | `loggen --out data/synthetic_small_seed08.log --lines 375 --dist zipf --seed 8 --malformed-rate 0.1 --blank-rate 0.05` | 35681 | `206233b991dfd7605023d13844d0a5ecf8d4766c66412af76f7a6006cea113df` |
| D10 | `synthetic_small_seed09.log` | `loggen --out data/synthetic_small_seed09.log --lines 472 --dist zipf --seed 9 --malformed-rate 0.1 --blank-rate 0.05` | 43830 | `3ec4543eaf11dbc8aee612252b2c6516461a7022eb7908c784ea40cd36e1bd39` |
| D10 | `synthetic_small_seed10.log` | `loggen --out data/synthetic_small_seed10.log --lines 118 --dist zipf --seed 10 --malformed-rate 0.1 --blank-rate 0.05` | 11722 | `201981684eb8d78de87e9102fdaaa20352fcd653e62beec98451f9f530c0ba2b` |
| D10 | `synthetic_small_seed11.log` | `loggen --out data/synthetic_small_seed11.log --lines 215 --dist zipf --seed 11 --malformed-rate 0.1 --blank-rate 0.05` | 20318 | `30bb857dc4ad60273a68baf5bb616f664a9650552fb896c8e8e2cc616db35417` |
| D10 | `synthetic_small_seed12.log` | `loggen --out data/synthetic_small_seed12.log --lines 312 --dist zipf --seed 12 --malformed-rate 0.1 --blank-rate 0.05` | 29839 | `9763802ce46d754875e0a15fce547ada528f29194d7975b0d46d7f05ae198e38` |
| D10 | `synthetic_small_seed13.log` | `loggen --out data/synthetic_small_seed13.log --lines 409 --dist zipf --seed 13 --malformed-rate 0.1 --blank-rate 0.05` | 38920 | `6f3a2a4345f66e26899091d5d15c439eed5a28fd1268c7c2efbdefc8402a60f5` |
| D10 | `synthetic_small_seed14.log` | `loggen --out data/synthetic_small_seed14.log --lines 55 --dist zipf --seed 14 --malformed-rate 0.1 --blank-rate 0.05` | 5660 | `837c6270739e51fe8d5639a21d79f9cc7a8368c750ba8b1de743099490564bb9` |
| D10 | `synthetic_small_seed15.log` | `loggen --out data/synthetic_small_seed15.log --lines 152 --dist zipf --seed 15 --malformed-rate 0.1 --blank-rate 0.05` | 14354 | `078b40b9d5ebd30c46231c65fc237c8ac6e56e96e0f323e33e45bf13c25892ce` |
| D10 | `synthetic_small_seed16.log` | `loggen --out data/synthetic_small_seed16.log --lines 249 --dist zipf --seed 16 --malformed-rate 0.1 --blank-rate 0.05` | 22918 | `949261250df43c85b53ce23d0749249e2b085877b29d3fd0e1355243065568c7` |
| D10 | `synthetic_small_seed17.log` | `loggen --out data/synthetic_small_seed17.log --lines 346 --dist zipf --seed 17 --malformed-rate 0.1 --blank-rate 0.05` | 31954 | `0f47913abb31616c8d31fd8ed0f038cc564540e4461f88eb4490d94078ddd65b` |
| D10 | `synthetic_small_seed18.log` | `loggen --out data/synthetic_small_seed18.log --lines 443 --dist zipf --seed 18 --malformed-rate 0.1 --blank-rate 0.05` | 42055 | `467d6048e669f4f7774dbb6c82d69298fadfb1fc8841c7a2282e6ee92875e4a9` |
| D10 | `synthetic_small_seed19.log` | `loggen --out data/synthetic_small_seed19.log --lines 89 --dist zipf --seed 19 --malformed-rate 0.1 --blank-rate 0.05` | 8851 | `61ad689b4f479e518c00c9d35f6ba5aec8a3ac34cee2326521b4902fe3c1f340` |
| D10 | `synthetic_small_seed20.log` | `loggen --out data/synthetic_small_seed20.log --lines 186 --dist zipf --seed 20 --malformed-rate 0.1 --blank-rate 0.05` | 17311 | `15bba35004592225ae9a112c0ee2cb28fd23f51088160db988cdeccf607725a9` |
