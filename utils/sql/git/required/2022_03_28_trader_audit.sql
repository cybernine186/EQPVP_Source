DROP TABLE IF EXISTS `trader`;
CREATE TABLE `trader` (
  `char_id` int(10) UNSIGNED NOT NULL DEFAULT '0',
  `item_id` int(10) UNSIGNED NOT NULL DEFAULT '0',
  `serialnumber` int(10) UNSIGNED NOT NULL DEFAULT '0',
  `charges` int(11) NOT NULL DEFAULT '0',
  `item_cost` int(10) UNSIGNED NOT NULL DEFAULT '0',
  `slot_id` tinyint(3) UNSIGNED NOT NULL DEFAULT '0'
) ENGINE=InnoDB DEFAULT CHARSET=latin1;

ALTER TABLE `trader`
  ADD PRIMARY KEY (`char_id`,`serialnumber`),
  ADD UNIQUE KEY `char_id_2` (`char_id`,`slot_id`),
  ADD KEY `char_id` (`char_id`,`item_id`,`serialnumber`,`charges`,`item_cost`,`slot_id`);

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

ALTER TABLE `trader_audit`
  ADD KEY `time` (`time`,`seller_id`,`buyer_id`,`item_id`,`quantity`,`cost_pp`,`cost_gp`,`cost_sp`,`cost_cp`,`trantype`);