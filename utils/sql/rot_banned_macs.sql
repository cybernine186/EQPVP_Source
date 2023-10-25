CREATE TABLE `banned_macs` (
	`mac_address` BIGINT(19) NOT NULL,
	`notes` VARCHAR(50) NULL DEFAULT NULL COLLATE 'utf8mb4_0900_ai_ci',
	PRIMARY KEY (`mac_address`) USING BTREE
)
COLLATE='utf8mb4_0900_ai_ci'
ENGINE=InnoDB
;