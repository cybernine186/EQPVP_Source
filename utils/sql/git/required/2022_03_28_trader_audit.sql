DROP TABLE IF EXISTS `trader_audit`;
CREATE TABLE `trader_audit` (
  `time` datetime NOT NULL DEFAULT '0000-00-00 00:00:00',
  `seller_id` int(11) NOT NULL DEFAULT '0',
  `buyer_id` int(1) NOT NULL DEFAULT '0',
  `item_id` int(11) NOT NULL DEFAULT '0',
  `quantity` int(11) NOT NULL DEFAULT '0',
  `cost_pp` int(11) NOT NULL DEFAULT '0',
  `cost_gp` int(11) NOT NULL DEFAULT '0',
  `cost_sp` int(11) NOT NULL DEFAULT '0',
  `cost_cp` int(11) NOT NULL DEFAULT '0',
  `trantype` tinyint(4) NOT NULL DEFAULT '0'
) ENGINE=InnoDB DEFAULT CHARSET=latin1;