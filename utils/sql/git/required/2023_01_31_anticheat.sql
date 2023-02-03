
--
-- Table structure for table `anticheat_checksum`
--

CREATE TABLE `anticheat_checksum` (
  `id` int(11) NOT NULL,
  `opcode` varchar(30) NOT NULL,
  `checksum` varchar(30) NOT NULL,
  `notes` text DEFAULT NULL,
  `timestamp` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Dumping data for table `anticheat_checksum`
--

INSERT INTO `anticheat_checksum` (`id`, `opcode`, `checksum`, `notes`, `timestamp`) VALUES
(1, 'OP_World_Client_CRC1', '37686861757846063', NULL, '2021-11-15 09:52:05'),
(2, 'OP_World_Client_CRC2', '3244939769462504', NULL, '2021-11-15 09:52:26'),
(3, 'OP_World_Client_CRC3', '260184688188275', NULL, '2021-11-15 09:52:44'),
(4, 'AntiCheatChecksum', '5874565248589', NULL, '2022-04-18 20:07:24'),
(5, 'AntiCheatFileChecksum', '1826327200', NULL, '2022-12-15 17:09:12');

-- --------------------------------------------------------

--
-- Table structure for table `anticheat_checksum_dump`
--

CREATE TABLE `anticheat_checksum_dump` (
  `id` int(11) NOT NULL,
  `acct_id` int(11) NOT NULL,
  `acct_name` varchar(30) NOT NULL,
  `opcode` varchar(20) NOT NULL,
  `checksum` varchar(20) NOT NULL,
  `dump` text NOT NULL,
  `timestamp` timestamp NOT NULL DEFAULT current_timestamp()
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

-- --------------------------------------------------------

--
-- Table structure for table `anticheat_checksum_files`
--

CREATE TABLE `anticheat_checksum_files` (
  `id` int(11) NOT NULL,
  `zoneidnumber` int(4) NOT NULL,
  `short_name` varchar(32) NOT NULL,
  `file_name` varchar(20) NOT NULL,
  `checksum` varchar(20) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Dumping data for table `anticheat_checksum_files`
--

INSERT INTO `anticheat_checksum_files` (`id`, `zoneidnumber`, `short_name`, `file_name`, `checksum`) VALUES
(1, 154, 'acrylia', 'acrylia.s3d', '2366555973'),
(2, 71, 'airplane', 'airplane.s3d', '3484475367'),
(3, 55, 'akanon', 'akanon.s3d', '1002657100'),
(4, 179, 'akheva', 'akheva.s3d', '2509786028'),
(5, 171, 'thegrey', 'thegrey.s3d', '3766143165'),
(6, 77, 'arena', 'arena.s3d', '2449412531'),
(9, 36, 'befallen', 'befallen.s3d', '738050385'),
(10, 16, 'beholder', 'beholder.s3d', '2349955620'),
(11, 17, 'blackburrow', 'blackburrow.s3d', '2472380801'),
(12, 209, 'bothunder', 'bothunder.s3d', '1724111193'),
(13, 87, 'burningwood', 'burningwood.s3d', '1050291391'),
(14, 68, 'butcher', 'butcher.s3d', '1022212574'),
(15, 106, 'cabeast', 'cabeast.s3d', '2095296964'),
(16, 82, 'cabwest', 'cabwest.s3d', '1780777027'),
(17, 70, 'cauldron', 'cauldron.s3d', '3703149744'),
(18, 48, 'cazicthule', 'cazicthule.s3d', '970472700'),
(19, 105, 'charasis', 'charasis.s3d', '3603051669'),
(20, 103, 'chardok', 'chardok.s3d', '4119505865'),
(21, 90, 'citymist', 'citymist.s3d', '4167194215'),
(22, 190, 'clz', 'clz.s3d', '0'),
(23, 117, 'cobaltscar', 'cobaltscar.s3d', '2425465678'),
(24, 200, 'codecay', 'codecay.s3d', '1306005652'),
(25, 21, 'commons', 'commons.s3d', '2785941021'),
(26, 58, 'crushbone', 'crushbone.s3d', '603445473'),
(27, 121, 'crystal', 'crystal.s3d', '1251302358'),
(28, 26, 'cshome', 'cshome.s3d', '2347899206'),
(29, 104, 'dalnir', 'dalnir.s3d', '2427125771'),
(30, 174, 'dawnshroud', 'dawnshroud.s3d', '1834609893'),
(31, 86, 'dreadlands', 'dreadlands.s3d', '6204547'),
(32, 81, 'droga', 'droga.s3d', '364233792'),
(33, 15, 'eastkarana', 'eastkarana.s3d', '1658479146'),
(34, 116, 'eastwastes', 'eastwastes.s3d', '3758285242'),
(35, 153, 'echo', 'echo.s3d', '1411007201'),
(36, 22, 'ecommons', 'ecommons.s3d', '528669426'),
(37, 94, 'emeraldjungle', 'emeraldjungle.s3d', '1440329818'),
(38, 24, 'erudnext', 'erudnext.s3d', '2154722922'),
(39, 23, 'erudnint', 'erudnint.s3d', '1036532425'),
(40, 98, 'erudsxing', 'erudsxing.s3d', '3502065431'),
(42, 30, 'everfrost', 'everfrost.s3d', '3394971637'),
(43, 72, 'fearplane', 'fearplane.s3d', '3764486052'),
(44, 47, 'feerrott', 'feerrott.s3d', '837850995'),
(45, 61, 'felwithea', 'felwithea.s3d', '2476847721'),
(46, 62, 'felwitheb', 'felwitheb.s3d', '1527834133'),
(47, 78, 'fieldofbone', 'fieldofbone.s3d', '2121661602'),
(48, 84, 'firiona', 'firiona.s3d', '1943070949'),
(49, 10, 'freporte', 'freporte.s3d', '4142132496'),
(50, 8, 'freportn', 'freportn.s3d', '2600014798'),
(51, 9, 'freportw', 'freportw.s3d', '3076817845'),
(52, 92, 'frontiermtns', 'frontiermtns.s3d', '1681533373'),
(53, 111, 'frozenshadow', 'frozenshadow.s3d', '2374933026'),
(54, 157, 'fungusgrove', 'fungusgrove.s3d', '2848473497'),
(55, 54, 'gfaydark', 'gfaydark.s3d', '427142584'),
(56, 118, 'greatdivide', 'greatdivide.s3d', '2102629979'),
(57, 163, 'griegsend', 'griegsend.s3d', '2233689068'),
(58, 167, 'grimling', 'grimling.s3d', '286690328'),
(59, 52, 'grobb', 'grobb.s3d', '3534374524'),
(60, 127, 'growthplane', 'growthplane.s3d', '1932221044'),
(61, 66, 'gukbottom', 'gukbottom.s3d', '2701918277'),
(62, 65, 'guktop', 'guktop.s3d', '3826540576'),
(63, 29, 'halas', 'halas.s3d', '3896095201'),
(64, 76, 'hateplane', 'hateplane.s3d', '2997526940'),
(65, 6, 'highkeep', 'highkeep.s3d', '115924717'),
(67, 407, 'highpasshold', 'highpasshold.s3d', '1666839025'),
(68, 211, 'hohonora', 'hohonora.s3d', '3124071801'),
(69, 220, 'hohonorb', 'hohonorb.s3d', '1142862076'),
(70, 39, 'hole', 'hole.s3d', '3526073638'),
(71, 166, 'hollowshade', 'hollowshade.s3d', '2511028397'),
(72, 110, 'iceclad', 'iceclad.s3d', '1931350361'),
(73, 46, 'innothule', 'innothule.s3d', '2714707018'),
(74, 181, 'jaggedpine', 'jaggedpine.s3d', '3535412157'),
(75, 113, 'kael', 'kael.s3d', '3030806952'),
(76, 88, 'kaesora', 'kaesora.s3d', '3013416772'),
(77, 60, 'kaladima', 'kaladima.s3d', '1908402825'),
(78, 67, 'kaladimb', 'kaladimb.s3d', '1622608639'),
(79, 102, 'karnor', 'karnor.s3d', '4058757527'),
(80, 160, 'katta', 'katta.s3d', '531581603'),
(81, 64, 'kedge', 'kedge.s3d', '499012920'),
(82, 74, 'kerraridge', 'kerraridge.s3d', '3431525776'),
(83, 20, 'kithicor', 'kithicor.s3d', '3983163170'),
(84, 97, 'kurn', 'kurn.s3d', '4184108473'),
(85, 85, 'lakeofillomen', 'lakeofillomen.s3d', '1548091575'),
(86, 51, 'lakerathe', 'lakerathe.s3d', '1315706946'),
(87, 27, 'lavastorm', 'lavastorm.s3d', '970476865'),
(88, 169, 'letalis', 'letalis.s3d', '565792389'),
(89, 57, 'lfaydark', 'lfaydark.s3d', '481959331'),
(90, 184, 'load', 'load.s3d', '2250469485'),
(91, 185, 'load2', 'load2.s3d', '1882232543'),
(92, 173, 'maiden', 'maiden.s3d', '2473509430'),
(93, 126, 'mischiefplane', 'mischiefplane.s3d', '2096184913'),
(94, 59, 'mistmoore', 'mistmoore.s3d', '3771904699'),
(95, 33, 'misty', 'misty.s3d', '151130939'),
(96, 168, 'mseru', 'mseru.s3d', '3854369906'),
(97, 44, 'najena', 'najena.s3d', '3670981602'),
(98, 123, 'necropolis', 'necropolis.s3d', '3239810721'),
(99, 28, 'nektropos', 'nektropos.s3d', '0'),
(100, 40, 'neriaka', 'neriaka.s3d', '1658647129'),
(101, 41, 'neriakb', 'neriakb.s3d', '615906321'),
(102, 42, 'neriakc', 'neriakc.s3d', '2987095023'),
(104, 161, 'netherbian', 'netherbian.s3d', '2186208611'),
(105, 152, 'nexus', 'nexus.s3d', '635877958'),
(106, 221, 'nightmareb', 'nightmareb.s3d', '1326215499'),
(107, 13, 'northkarana', 'northkarana.s3d', '1107800413'),
(108, 34, 'nro', 'nro.s3d', '3098486620'),
(109, 107, 'nurga', 'nurga.s3d', '273065326'),
(110, 37, 'oasis', 'oasis.s3d', '3217433608'),
(111, 49, 'oggok', 'oggok.s3d', '1487154343'),
(112, 69, 'oot', 'oot.s3d', '1543413387'),
(113, 93, 'overthere', 'overthere.s3d', '1556369891'),
(114, 75, 'paineel', 'paineel.s3d', '360858127'),
(115, 156, 'paludal', 'paludal.s3d', '262785339'),
(116, 18, 'paw', 'paw.s3d', '1846720607'),
(117, 73, 'permafrost', 'permafrost.s3d', '2996572000'),
(118, 215, 'poair', 'poair.s3d', '1102912048'),
(119, 205, 'podisease', 'podisease.s3d', '2672122833'),
(120, 218, 'poeartha', 'poeartha.s3d', '2285492368'),
(121, 222, 'poearthb', 'poearthb.s3d', '2501647094'),
(122, 217, 'pofire', 'pofire.s3d', '2053848978'),
(123, 206, 'poinnovation', 'poinnovation.s3d', '2387019281'),
(124, 201, 'pojustice', 'pojustice.s3d', '3428359829'),
(125, 202, 'poknowledge', 'poknowledge.s3d', '56125343'),
(126, 204, 'ponightmare', 'ponightmare.s3d', '1652894397'),
(127, 210, 'postorms', 'postorms.s3d', '3603316310'),
(128, 214, 'potactics', 'potactics.s3d', '3976666063'),
(129, 219, 'potimea', 'potimea.s3d', '1213337883'),
(130, 223, 'potimeb', 'potimeb.s3d', '3897708182'),
(131, 207, 'potorment', 'potorment.s3d', '2520571366'),
(132, 203, 'potranquility', 'potranquility.s3d', '3224735115'),
(133, 208, 'povalor', 'povalor.s3d', '4030842643'),
(134, 213, 'powar', 'powar.s3d', '4110063317'),
(135, 216, 'powater', 'powater.s3d', '3180018628'),
(136, 45, 'qcat', 'qcat.s3d', '1550474389'),
(137, 12, 'qey2hh1', 'qey2hh1.s3d', '827260728'),
(138, 1, 'qeynos', 'qeynos.s3d', '3280013294'),
(139, 2, 'qeynos2', 'qeynos2.s3d', '255563535'),
(140, 4, 'qeytoqrg', 'qeytoqrg.s3d', '1970118853'),
(141, 3, 'qrg', 'qrg.s3d', '1601474448'),
(142, 50, 'rathemtn', 'rathemtn.s3d', '3127493986'),
(143, 19, 'rivervale', 'rivervale.s3d', '2419707330'),
(144, 11, 'runnyeye', 'runnyeye.s3d', '1258136207'),
(145, 175, 'scarlet', 'scarlet.s3d', '1577072347'),
(146, 89, 'sebilis', 'sebilis.s3d', '3765043540'),
(147, 165, 'shadeweaver', 'shadeweaver.s3d', '3021412679'),
(148, 150, 'shadowhaven', 'shadowhaven.s3d', '3505870625'),
(149, 187, 'shadowrest', 'shadowrest.s3d', '433548075'),
(151, 125, 'sirens', 'sirens.s3d', '3746658773'),
(152, 91, 'skyfire', 'skyfire.s3d', '2544721308'),
(153, 114, 'skyshrine', 'skyshrine.s3d', '1454985257'),
(154, 128, 'sleeper', 'sleeper.s3d', '2920078420'),
(155, 31, 'soldunga', 'soldunga.s3d', '3198157505'),
(156, 32, 'soldungb', 'soldungb.s3d', '3545179414'),
(157, 212, 'solrotower', 'solrotower.s3d', '675013601'),
(158, 80, 'soltemple', 'soltemple.s3d', '1549695236'),
(159, 14, 'southkarana', 'southkarana.s3d', '3535309011'),
(160, 35, 'sro', 'sro.s3d', '2400122647'),
(161, 159, 'sseru', 'sseru.s3d', '4261702557'),
(162, 162, 'ssratemple', 'ssratemple.s3d', '3610091702'),
(163, 56, 'steamfont', 'steamfont.s3d', '3953758058'),
(164, 100, 'stonebrunt', 'stonebrunt.s3d', '400338798'),
(165, 83, 'swampofnohope', 'swampofnohope.s3d', '2999414148'),
(166, 124, 'templeveeshan', 'templeveeshan.s3d', '4215459169'),
(167, 172, 'tenebrous', 'tenebrous.s3d', '3155968836'),
(168, 164, 'thedeep', 'thedeep.s3d', '4204040892'),
(169, 115, 'thurgadina', 'thurgadina.s3d', '369222107'),
(170, 129, 'thurgadinb', 'thurgadinb.s3d', '955188138'),
(171, 96, 'timorous', 'timorous.s3d', '3049536663'),
(172, 38, 'tox', 'tox.s3d', '4291469462'),
(173, 95, 'trakanon', 'trakanon.s3d', '939020104'),
(174, 183, 'tutorial', 'tutorial.s3d', '14474310'),
(175, 170, 'twilight', 'twilight.s3d', '507862889'),
(176, 176, 'umbral', 'umbral.s3d', '1658967236'),
(177, 63, 'unrest', 'unrest.s3d', '1953590916'),
(178, 108, 'veeshan', 'veeshan.s3d', '2038593091'),
(179, 109, 'veksar', 'veksar.s3d', '2062437486'),
(180, 112, 'velketor', 'velketor.s3d', '1679737143'),
(181, 158, 'vexthal', 'vexthal.s3d', '2900415703'),
(182, 119, 'wakening', 'wakening.s3d', '2580104219'),
(183, 101, 'warrens', 'warrens.s3d', '2097149728'),
(184, 79, 'warslikswood', 'warslikswood.s3d', '3748285680'),
(185, 120, 'westwastes', 'westwastes.s3d', '137506149'),
(186, 25, 'nektulos', 'nektulos.s3d', '183041182'),
(187, 151, 'bazaar', 'bazaar.s3d', '2521382088'),
(191, 420, 'misfits', 'misfits.s3d', '0'),
(256, 154, 'acrylia', 'acrylia.eqg', '0'),
(257, 71, 'airplane', 'airplane.eqg', '0'),
(258, 55, 'akanon', 'akanon.eqg', '0'),
(259, 179, 'akheva', 'akheva.eqg', '0'),
(260, 171, 'thegrey', 'thegrey.eqg', '0'),
(261, 77, 'arena', 'arena.eqg', '0'),
(264, 36, 'befallen', 'befallen.eqg', '0'),
(265, 16, 'beholder', 'beholder.eqg', '0'),
(266, 17, 'blackburrow', 'blackburrow.eqg', '0'),
(267, 209, 'bothunder', 'bothunder.eqg', '0'),
(268, 87, 'burningwood', 'burningwood.eqg', '0'),
(269, 68, 'butcher', 'butcher.eqg', '0'),
(270, 106, 'cabeast', 'cabeast.eqg', '0'),
(271, 82, 'cabwest', 'cabwest.eqg', '0'),
(272, 70, 'cauldron', 'cauldron.eqg', '0'),
(273, 48, 'cazicthule', 'cazicthule.eqg', '0'),
(274, 105, 'charasis', 'charasis.eqg', '0'),
(275, 103, 'chardok', 'chardok.eqg', '0'),
(276, 90, 'citymist', 'citymist.eqg', '0'),
(277, 190, 'clz', 'clz.eqg', '3160992593'),
(278, 117, 'cobaltscar', 'cobaltscar.eqg', '0'),
(279, 200, 'codecay', 'codecay.eqg', '0'),
(280, 21, 'commons', 'commons.eqg', '0'),
(281, 58, 'crushbone', 'crushbone.eqg', '0'),
(282, 121, 'crystal', 'crystal.eqg', '0'),
(283, 26, 'cshome', 'cshome.eqg', '0'),
(284, 104, 'dalnir', 'dalnir.eqg', '0'),
(285, 174, 'dawnshroud', 'dawnshroud.eqg', '0'),
(286, 86, 'dreadlands', 'dreadlands.eqg', '0'),
(287, 81, 'droga', 'droga.eqg', '0'),
(288, 15, 'eastkarana', 'eastkarana.eqg', '0'),
(289, 116, 'eastwastes', 'eastwastes.eqg', '0'),
(290, 153, 'echo', 'echo.eqg', '0'),
(291, 22, 'ecommons', 'ecommons.eqg', '0'),
(292, 94, 'emeraldjungle', 'emeraldjungle.eqg', '0'),
(293, 24, 'erudnext', 'erudnext.eqg', '0'),
(294, 23, 'erudnint', 'erudnint.eqg', '0'),
(295, 98, 'erudsxing', 'erudsxing.eqg', '0'),
(297, 30, 'everfrost', 'everfrost.eqg', '0'),
(298, 72, 'fearplane', 'fearplane.eqg', '0'),
(299, 47, 'feerrott', 'feerrott.eqg', '0'),
(300, 61, 'felwithea', 'felwithea.eqg', '0'),
(301, 62, 'felwitheb', 'felwitheb.eqg', '0'),
(302, 78, 'fieldofbone', 'fieldofbone.eqg', '0'),
(303, 84, 'firiona', 'firiona.eqg', '0'),
(304, 10, 'freporte', 'freporte.eqg', '0'),
(305, 8, 'freportn', 'freportn.eqg', '0'),
(306, 9, 'freportw', 'freportw.eqg', '0'),
(307, 92, 'frontiermtns', 'frontiermtns.eqg', '0'),
(308, 111, 'frozenshadow', 'frozenshadow.eqg', '0'),
(309, 157, 'fungusgrove', 'fungusgrove.eqg', '0'),
(310, 54, 'gfaydark', 'gfaydark.eqg', '0'),
(311, 118, 'greatdivide', 'greatdivide.eqg', '0'),
(312, 163, 'griegsend', 'griegsend.eqg', '0'),
(313, 167, 'grimling', 'grimling.eqg', '0'),
(314, 52, 'grobb', 'grobb.eqg', '0'),
(315, 127, 'growthplane', 'growthplane.eqg', '0'),
(316, 66, 'gukbottom', 'gukbottom.eqg', '0'),
(317, 65, 'guktop', 'guktop.eqg', '0'),
(318, 29, 'halas', 'halas.eqg', '0'),
(319, 76, 'hateplane', 'hateplane.eqg', '0'),
(320, 6, 'highkeep', 'highkeep.eqg', '0'),
(322, 407, 'highpasshold', 'highpasshold.eqg', '0'),
(323, 211, 'hohonora', 'hohonora.eqg', '0'),
(324, 220, 'hohonorb', 'hohonorb.eqg', '0'),
(325, 39, 'hole', 'hole.eqg', '0'),
(326, 166, 'hollowshade', 'hollowshade.eqg', '0'),
(327, 110, 'iceclad', 'iceclad.eqg', '0'),
(328, 46, 'innothule', 'innothule.eqg', '0'),
(329, 181, 'jaggedpine', 'jaggedpine.eqg', '0'),
(330, 113, 'kael', 'kael.eqg', '0'),
(331, 88, 'kaesora', 'kaesora.eqg', '0'),
(332, 60, 'kaladima', 'kaladima.eqg', '0'),
(333, 67, 'kaladimb', 'kaladimb.eqg', '0'),
(334, 102, 'karnor', 'karnor.eqg', '0'),
(335, 160, 'katta', 'katta.eqg', '0'),
(336, 64, 'kedge', 'kedge.eqg', '0'),
(337, 74, 'kerraridge', 'kerraridge.eqg', '0'),
(338, 20, 'kithicor', 'kithicor.eqg', '0'),
(339, 97, 'kurn', 'kurn.eqg', '0'),
(340, 85, 'lakeofillomen', 'lakeofillomen.eqg', '0'),
(341, 51, 'lakerathe', 'lakerathe.eqg', '0'),
(342, 27, 'lavastorm', 'lavastorm.eqg', '0'),
(343, 169, 'letalis', 'letalis.eqg', '0'),
(344, 57, 'lfaydark', 'lfaydark.eqg', '0'),
(345, 184, 'load', 'load.eqg', '0'),
(346, 185, 'load2', 'load2.eqg', '3980527548'),
(347, 173, 'maiden', 'maiden.eqg', '0'),
(348, 126, 'mischiefplane', 'mischiefplane.eqg', '0'),
(349, 59, 'mistmoore', 'mistmoore.eqg', '0'),
(350, 33, 'misty', 'misty.eqg', '0'),
(351, 168, 'mseru', 'mseru.eqg', '0'),
(352, 44, 'najena', 'najena.eqg', '0'),
(353, 123, 'necropolis', 'necropolis.eqg', '0'),
(354, 28, 'nektropos', 'nektropos.eqg', '0'),
(355, 40, 'neriaka', 'neriaka.eqg', '0'),
(356, 41, 'neriakb', 'neriakb.eqg', '0'),
(357, 42, 'neriakc', 'neriakc.eqg', '0'),
(359, 161, 'netherbian', 'netherbian.eqg', '0'),
(360, 152, 'nexus', 'nexus.eqg', '0'),
(361, 221, 'nightmareb', 'nightmareb.eqg', '0'),
(362, 13, 'northkarana', 'northkarana.eqg', '0'),
(363, 34, 'nro', 'nro.eqg', '0'),
(364, 107, 'nurga', 'nurga.eqg', '0'),
(365, 37, 'oasis', 'oasis.eqg', '0'),
(366, 49, 'oggok', 'oggok.eqg', '0'),
(367, 69, 'oot', 'oot.eqg', '0'),
(368, 93, 'overthere', 'overthere.eqg', '0'),
(369, 75, 'paineel', 'paineel.eqg', '0'),
(370, 156, 'paludal', 'paludal.eqg', '0'),
(371, 18, 'paw', 'paw.eqg', '0'),
(372, 73, 'permafrost', 'permafrost.eqg', '0'),
(373, 215, 'poair', 'poair.eqg', '0'),
(374, 205, 'podisease', 'podisease.eqg', '0'),
(375, 218, 'poeartha', 'poeartha.eqg', '0'),
(376, 222, 'poearthb', 'poearthb.eqg', '0'),
(377, 217, 'pofire', 'pofire.eqg', '0'),
(378, 206, 'poinnovation', 'poinnovation.eqg', '0'),
(379, 201, 'pojustice', 'pojustice.eqg', '0'),
(380, 202, 'poknowledge', 'poknowledge.eqg', '0'),
(381, 204, 'ponightmare', 'ponightmare.eqg', '0'),
(382, 210, 'postorms', 'postorms.eqg', '0'),
(383, 214, 'potactics', 'potactics.eqg', '0'),
(384, 219, 'potimea', 'potimea.eqg', '0'),
(385, 223, 'potimeb', 'potimeb.eqg', '0'),
(386, 207, 'potorment', 'potorment.eqg', '0'),
(387, 203, 'potranquility', 'potranquility.eqg', '0'),
(388, 208, 'povalor', 'povalor.eqg', '0'),
(389, 213, 'powar', 'powar.eqg', '0'),
(390, 216, 'powater', 'powater.eqg', '0'),
(391, 45, 'qcat', 'qcat.eqg', '0'),
(392, 12, 'qey2hh1', 'qey2hh1.eqg', '0'),
(393, 1, 'qeynos', 'qeynos.eqg', '0'),
(394, 2, 'qeynos2', 'qeynos2.eqg', '0'),
(395, 4, 'qeytoqrg', 'qeytoqrg.eqg', '0'),
(396, 3, 'qrg', 'qrg.eqg', '0'),
(397, 50, 'rathemtn', 'rathemtn.eqg', '0'),
(398, 19, 'rivervale', 'rivervale.eqg', '0'),
(399, 11, 'runnyeye', 'runnyeye.eqg', '0'),
(400, 175, 'scarlet', 'scarlet.eqg', '0'),
(401, 89, 'sebilis', 'sebilis.eqg', '0'),
(402, 165, 'shadeweaver', 'shadeweaver.eqg', '0'),
(403, 150, 'shadowhaven', 'shadowhaven.eqg', '0'),
(404, 187, 'shadowrest', 'shadowrest.eqg', '0'),
(406, 125, 'sirens', 'sirens.eqg', '0'),
(407, 91, 'skyfire', 'skyfire.eqg', '0'),
(408, 114, 'skyshrine', 'skyshrine.eqg', '0'),
(409, 128, 'sleeper', 'sleeper.eqg', '0'),
(410, 31, 'soldunga', 'soldunga.eqg', '0'),
(411, 32, 'soldungb', 'soldungb.eqg', '0'),
(412, 212, 'solrotower', 'solrotower.eqg', '0'),
(413, 80, 'soltemple', 'soltemple.eqg', '0'),
(414, 14, 'southkarana', 'southkarana.eqg', '0'),
(415, 35, 'sro', 'sro.eqg', '0'),
(416, 159, 'sseru', 'sseru.eqg', '0'),
(417, 162, 'ssratemple', 'ssratemple.eqg', '0'),
(418, 56, 'steamfont', 'steamfont.eqg', '0'),
(419, 100, 'stonebrunt', 'stonebrunt.eqg', '0'),
(420, 83, 'swampofnohope', 'swampofnohope.eqg', '0'),
(421, 124, 'templeveeshan', 'templeveeshan.eqg', '0'),
(422, 172, 'tenebrous', 'tenebrous.eqg', '0'),
(423, 164, 'thedeep', 'thedeep.eqg', '0'),
(424, 115, 'thurgadina', 'thurgadina.eqg', '0'),
(425, 129, 'thurgadinb', 'thurgadinb.eqg', '0'),
(426, 96, 'timorous', 'timorous.eqg', '0'),
(427, 38, 'tox', 'tox.eqg', '0'),
(428, 95, 'trakanon', 'trakanon.eqg', '0'),
(429, 183, 'tutorial', 'tutorial.eqg', '0'),
(430, 170, 'twilight', 'twilight.eqg', '0'),
(431, 176, 'umbral', 'umbral.eqg', '0'),
(432, 63, 'unrest', 'unrest.eqg', '0'),
(433, 108, 'veeshan', 'veeshan.eqg', '0'),
(434, 109, 'veksar', 'veksar.eqg', '0'),
(435, 112, 'velketor', 'velketor.eqg', '0'),
(436, 158, 'vexthal', 'vexthal.eqg', '0'),
(437, 119, 'wakening', 'wakening.eqg', '0'),
(438, 101, 'warrens', 'warrens.eqg', '0'),
(439, 79, 'warslikswood', 'warslikswood.eqg', '0'),
(440, 120, 'westwastes', 'westwastes.eqg', '0'),
(441, 25, 'nektulos', 'nektulos.eqg', '0'),
(442, 151, 'bazaar', 'bazaar.eqg', '0'),
(446, 420, 'misfits', 'misfits.eqg', '4212154500'),
(447, 0, 'ALL', 'spells_us.txt', '1989372042');

-- --------------------------------------------------------

--
-- Table structure for table `anticheat_client_patches`
--

CREATE TABLE `anticheat_client_patches` (
  `id` int(11) NOT NULL,
  `name` varchar(40) NOT NULL,
  `enabled` tinyint(1) NOT NULL DEFAULT 1,
  `min_expansion` tinyint(4) NOT NULL DEFAULT 0,
  `max_expansion` tinyint(4) NOT NULL DEFAULT 0,
  `content_flags` varchar(100) DEFAULT NULL,
  `content_flags_disabled` varchar(100) DEFAULT NULL,
  `description` text NOT NULL,
  `offset_address` int(11) NOT NULL,
  `value` varchar(100) NOT NULL,
  `size` smallint(6) NOT NULL,
  `technical` text NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Dumping data for table `anticheat_client_patches`
--

INSERT INTO `anticheat_client_patches` (`id`, `name`, `enabled`, `min_expansion`, `max_expansion`, `content_flags`, `content_flags_disabled`, `description`, `offset_address`, `value`, `size`, `technical`) VALUES
(1, 'FixDisableTargetIndicatorINI', 1, 0, 0, NULL, NULL, 'disable TargetIndicator .ini parse', 6049120, '\\xc3', 1, ''),
(2, 'FixDisableTargetIndicatorToggle', 1, 0, 0, NULL, NULL, 'disable TargetRingToggle function', 6045456, '\\xc2\\x04\\x00', 3, ''),
(3, 'FixSkeletonTextures', 1, 0, 0, NULL, NULL, 'Brown skeleton jnz -> jmp', 5851913, '\\xeb', 1, ''),
(4, 'FixGuildTagsNoNewline', 1, 0, 0, NULL, NULL, 'Enable character name and guild name on the same line instead of below/above each other.', 10318228, '\\x20', 1, ''),
(5, 'FixAllLuclinPcModelsOff0', 1, 0, 0, NULL, NULL, 'Force all Luclin models off.', 4793358, '\\x90\\x90\\x90\\x90\\x90', 5, '// 00492404 68 a0 7c 9c 00      PUSH       s_AllLuclinPcModelsOff_009c7ca0                  = \"AllLuclinPcModelsOff\"\r\n// 00492409 68 8c 55 9c 00      PUSH       s_Defaults_009c558c = \"Defaults\"\r\n// 0049240e e8 0d 83 16 00      CALL       FUN_005fa720                                     undefined FUN_005fa720(int* par'),
(6, 'FixAllLuclinPcModelsOff1', 1, 0, 0, NULL, NULL, 'Force all Luclin models off.', 4777296, '\\x90\\x90', 2, '// 0048e53b 68 a0 7c 9c 00		PUSH       s_AllLuclinPcModelsOff_009c7ca0                  = \"AllLuclinPcModelsOff\"\r\n// 0048e540 68 8c 55 9c 00		PUSH       s_Defaults_009c558c                              = \"Defaults\"\r\n// 0048e545 e8 36 c1 16 00		CALL       FUN_005fa680                                     undefined4 FUN_005fa680(int * pa\r\n// 0048e54a 83 c4 0c			ADD        ESP,0xc\r\n// 0048e54d 83 f8 01			CMP        EAX,0x1\r\n// 0048e550 75 07				JNZ        LAB_0048e559\r\n// 0048e552 5e					POP        ESI\r\n// 0048e553 33 c0				XOR        EAX,EAX\r\n// 0048e555 5b					POP        EBX\r\n// 0048e556 c2 08 00			RET        0x8'),
(7, 'FixUseLuclinElementals', 1, 0, 0, NULL, NULL, 'Force all Luclin models off.', 4794239, '\\x69', 1, '// 00492765 68 a8 80 9c 00		PUSH       s_UseLuclinElementals_009c80a8                   = \"UseLuclinElementals\"\r\n// 0049276a 68 8c 55 9c 00		PUSH       s_Defaults_009c558c                              = \"Defaults\"\r\n// 0049276f 88 9f 29 01 00 00	MOV        byte ptr [EDI + 0x129],BL\r\n// 00492775 e8 06 7f 16 00		CALL       FUN_005fa680                                     undefined4 FUN_005fa680(int * pa\r\n// 0049277a 83 c4 0c			ADD        ESP,0xc\r\n// 0049277d 83 f8 01			CMP        EAX,0x1\r\n// 00492780 0f 85 2c 02 00 00	JNZ        LAB_004929b2'),
(8, 'FixClientSideRegen', 1, 0, 0, NULL, NULL, 'Disable regen ticks // maybe hp', 4584046, '\\x90\\x90\\x90\\x90\\x90\\xE9\\xB3\\x01\\x00\\x00\\x90', 11, ''),
(9, 'FixAAWindowLessExp', 1, 0, 0, NULL, NULL, 'fix AA window to not be level 51', 6332884, '\\x00', 1, ''),
(10, 'FixAAWindowMoreExp', 1, 0, 0, NULL, NULL, 'fix AA window to not be level 51', 6332975, '\\x00', 1, ''),
(11, 'FixAAUnder51NoReset', 1, 0, 0, NULL, NULL, 'fix AA window to not be level 51', 6332722, '\\x00', 1, ''),
(12, 'FixNoBashChecks', 1, 0, 0, NULL, NULL, 'Disable Bash Checks', 4577530, '\\xeb', 1, '//         0045d8fa 74 20           JZ         LAB_0045d91c'),
(13, 'FixNoBashChecks0', 1, 0, 0, NULL, NULL, 'Disable Bash Checks', 4576316, '\\xe9\\x64\\x01\\x00\\x00', 5, '// switchD_0045d404::caseD_a'),
(14, 'FixNoBashChecks1', 1, 0, 0, NULL, NULL, 'Disable Bash Checks', 5910960, '\\x90\\x90', 2, '// 005a31ab 3d 2f 38 00 00      CMP        EAX, 0x382f\r\n// 005a31b0 75 07               JNZ        LAB_005a31b9'),
(15, 'FixSullonZekChecks0', 1, 0, 0, NULL, NULL, 'Remove Sullen Zek PVP Checks', 5892304, '\\x31\\xc0\\x40\\xc2\\x08\\x00', 6, '// ?NotOnSameDeity@EQPlayer@@QAEHPAV1@PAVEQ_Spell@@@Z_f_EQPlayer.obj\r\n\r\n// xor eax, eax; inc eax; ret 0x8'),
(16, 'FixSZCastSpell0', 1, 0, 0, NULL, NULL, 'Remove Sullen Zek PVP Checks', 4437220, '\\xeb', 1, '//        0043b4dd 83 3d 70        CMP        dword ptr [pvpservertype_DAT_00dcee70],0x4       = ??\r\n//        0043b4e4 75 5e           JNZ        LAB_0043b544\r\n\r\n // jnz -> jmp'),
(17, 'FixSZInvites0', 1, 0, 0, NULL, NULL, 'Remove Sullen Zek PVP Checks', 5394443, '\\xeb', 1, '//        00525004 83 3d 70        CMP        dword ptr [pvpservertype_DAT_00dcee70],0x4       = ??\r\n//        0052500b 75 1e           JNZ        LAB_0052502b\r\n\r\n// jnz -> jmp'),
(18, 'FixDuplicateAugs0', 1, 0, 0, NULL, NULL, 'Remove check for duplicate augments', 6980441, '\\x90\\x90', 2, '//         006a8359 75 6c           JNZ        LAB_006a83c7\r\n\r\n// jnz -> nop'),
(19, 'FixDisableLuclinHorses', 1, 0, 0, NULL, NULL, 'Disable Luclin Horses', 5824041, '\\x00', 1, '//0058de28 b0 01           MOV        AL,0x1`  ; 1 -> 0'),
(20, 'FixDuplicateAugs1', 1, 0, 0, NULL, NULL, 'Remove check for duplicate augments', 8113943, '\\x00', 1, '');

// shitty hack this in
update anticheat_client_patches set enabled = 0 where name like '%FixNoBashCheck%' limit 3;
update anticheat_client_patches set enabled = 1 where name = "FixNoBashChecks1" limit 1;
insert into anticheat_client_patches (name, enabled, offset_address, value, size, description, technical) values ("FixNoBashChecksPretendEpic", 1, 4577263, "\\x90\\xe9", 2, "Disable bash checks by inserting a jump that emulates having an Epic 2H equipped", "CMP itemID,0x2b2a; jz -> jmp");

--
-- Indexes for dumped tables
--

--
-- Indexes for table `anticheat_checksum`
--
ALTER TABLE `anticheat_checksum`
  ADD PRIMARY KEY (`id`),
  ADD KEY `opcode` (`opcode`);

--
-- Indexes for table `anticheat_checksum_dump`
--
ALTER TABLE `anticheat_checksum_dump`
  ADD PRIMARY KEY (`id`);

--
-- Indexes for table `anticheat_checksum_files`
--
ALTER TABLE `anticheat_checksum_files`
  ADD PRIMARY KEY (`id`);

--
-- Indexes for table `anticheat_client_patches`
--
ALTER TABLE `anticheat_client_patches`
  ADD PRIMARY KEY (`id`);

--
-- AUTO_INCREMENT for dumped tables
--

--
-- AUTO_INCREMENT for table `anticheat_checksum`
--
ALTER TABLE `anticheat_checksum`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=6;

--
-- AUTO_INCREMENT for table `anticheat_checksum_dump`
--
ALTER TABLE `anticheat_checksum_dump`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT;

--
-- AUTO_INCREMENT for table `anticheat_checksum_files`
--
ALTER TABLE `anticheat_checksum_files`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=448;

--
-- AUTO_INCREMENT for table `anticheat_client_patches`
--
ALTER TABLE `anticheat_client_patches`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT, AUTO_INCREMENT=21;
COMMIT;


DROP TABLE `eqemu`.`checksum`;
DROP TABLE `eqemu`.`checksum_dump`;
DROP TABLE `eqemu`.`checksum_files`;
