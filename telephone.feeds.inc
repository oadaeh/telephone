<?php
/**
 * @file
 * On behalf implementation of Feeds mapping API for telephone.module.
 */

/**
 * Implements hook_feeds_processor_targets().
 *
 * @see FeedsNodeProcessor::getMappingTargets().
 */
function telephone_feeds_processor_targets(string $entity_type, string $bundle_name): array {
  $targets = array();

  foreach (field_info_instances($entity_type, $bundle_name) as $name => $instance) {
    $info = field_info_field($name);

    if ($info['type'] == 'telephone') {
      $targets[$name] = array(
        'name' => check_plain($instance['label']),
        'callback' => 'telephone_feeds_set_target',
        'description' => t('The @label field of the entity.', array('@label' => $instance['label'])),
        'optional_unique' => TRUE,
        'unique_callbacks' => array('telephone_feeds_mapper_unique'),
      );
    }
  }

  return $targets;
}

/**
 * Callback function for mapping telephone field.
 *
 * @param FeedsSource $source
 *   The FeedsSource object.
 * @param object $entity
 *   The entity being processed.
 * @param string $target
 *   The name of the field to map to.
 * @param array $values
 *   The values to map.
 * @param array $mapping
 *   The mapping configuration.
 */
function telephone_feeds_set_target(FeedsSource $source, object $entity, string $target, array $values, array $mapping): void {
  $language = $mapping['language'];

  $info = field_info_field($target);

  // Iterate over all values.
  $field = isset($entity->$target) ? $entity->$target : array($language => array());
  $delta = 0;

  foreach ($values as $value) {
    if (is_object($value) && ($value instanceof FeedsElement)) {
      $value = $value->getValue();
    }

    if (is_scalar($value) && strlen($value)) {
      $field[$language][$delta]['value'] = (string) $value;
    }

    if ($info['cardinality'] == 1) {
      break;
    }
    $delta++;
  }

  $entity->{$target} = $field;
}

/**
 * Callback for finding existing entities by telephone field value.
 *
 * @param FeedsSource $source
 *   The Feed source.
 * @param string $entity_type
 *   Entity type for the entity to be processed.
 * @param string $bundle
 *   Bundle name for the entity to be processed.
 * @param string $target
 *   A string identifying the unique target on the entity.
 * @param array $values
 *   The unique values to be checked.
 *
 * @return int|null
 *   The existing entity ID, or NULL if no existing entity is found.
 */
function telephone_feeds_mapper_unique(FeedsSource $source, string $entity_type, string $bundle, string $target, array $values): ?int {
  $query = new EntityFieldQuery();
  $result = $query
    ->entityCondition('entity_type', $entity_type)
    ->entityCondition('bundle', $bundle)
    ->fieldCondition($target, 'value', $values)
    ->execute();

  if (!empty($result[$entity_type])) {
    return (int) key($result[$entity_type]);
  }

  return NULL;
}
