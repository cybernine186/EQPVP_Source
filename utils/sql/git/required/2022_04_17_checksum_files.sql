CREATE TABLE `checksum_files` (
  `id` int(11) NOT NULL,
  `zoneidnumber` int(4) NOT NULL,
  `short_name` varchar(32) NOT NULL,
  `file_name` varchar(20) NOT NULL,
  `checksum` varchar(20) NOT NULL
) ENGINE=InnoDB DEFAULT CHARSET=utf8mb4;

--
-- Indexes for dumped tables
--

--
-- Indexes for table `checksum_files`
--
ALTER TABLE `checksum_files`
  ADD PRIMARY KEY (`id`);

--
-- AUTO_INCREMENT for dumped tables
--

--
-- AUTO_INCREMENT for table `checksum_files`
--
ALTER TABLE `checksum_files`
  MODIFY `id` int(11) NOT NULL AUTO_INCREMENT;