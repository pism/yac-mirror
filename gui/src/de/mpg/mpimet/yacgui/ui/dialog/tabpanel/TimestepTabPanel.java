package de.mpg.mpimet.yacgui.ui.dialog.tabpanel;

import java.awt.BorderLayout;
import java.awt.event.ActionEvent;
import java.awt.event.ActionListener;
import java.beans.PropertyChangeEvent;
import java.beans.PropertyChangeListener;

import javax.swing.BoxLayout;
import javax.swing.JComboBox;
import javax.swing.JFormattedTextField;
import javax.swing.JLabel;
import javax.swing.JPanel;
import javax.swing.JTextField;
import javax.swing.border.EmptyBorder;

import de.mpg.mpimet.yacgui.controller.GuiController;
import de.mpg.mpimet.yacgui.model.Connection;
import de.mpg.mpimet.yacgui.model.Model.DataCollection;
import de.mpg.mpimet.yacgui.ui.dialog.collector.Collector;
import de.mpg.mpimet.yacgui.utils.Default;
import de.mpg.mpimet.yacgui.xml.CouplingOperation;
import de.mpg.mpimet.yacgui.xml.Timestep;
import de.mpg.mpimet.yacgui.xml.TimestepUnit;

public class TimestepTabPanel extends TabPanel {

	private static final long serialVersionUID = 1287116936937629062L;

	private static final String TITLE_TIMESTEP = "Timestep";

	private Timestep timestep = Default.TIMESTEP;
	
	private final String timestepUnit;
	
	private JFormattedTextField sourceTimestepInputField;
	
	private JFormattedTextField targetTimestepInputField;
	
	private JFormattedTextField couplingPeriodInputField;
	
	private JComboBox<String> operationList;
	
	private JFormattedTextField sourceTimeLagInputField;

	private JFormattedTextField targetTimeLagInputField;

	public TimestepTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2, TimestepUnit timestepUnit, 
			DataCollection collection) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2, collection);
		this.timestepUnit = timestepUnit.toString() + "s";
		this.timestep = collection.timestep;
		createLayout();
	}

	@Override
	protected void collect() {
		saveData();
		GuiController.getInstance().setCouplingData(connection, timestep);
	}

	@Override
	protected void createLayout() {
		setLayout(new BorderLayout(5, 5));

		// top: headline
		JPanel top = createHeadlinePanel(TITLE_TIMESTEP);

		// center
		JPanel center = createCenterPanel();
		JPanel timestepOptionsPanel = createTimestepOptionsPanel();
		center.add(timestepOptionsPanel);

		// bottom
		JPanel bottom = createBottomPanel();

		add(top, BorderLayout.PAGE_START);
		add(center, BorderLayout.CENTER);
		add(bottom, BorderLayout.PAGE_END);
	}

	private JPanel createTimestepOptionsPanel() {
		// the panel and its layout
		JPanel optionsPanel = new JPanel();
		optionsPanel
				.setLayout(new BoxLayout(optionsPanel, BoxLayout.PAGE_AXIS));

		// source timestep
		JPanel sourceTimestepPanel = new JPanel();
		JLabel sourceTimestepLabel = new JLabel("Source timestep: ");
		sourceTimestepPanel.add(sourceTimestepLabel);
		sourceTimestepInputField = new JFormattedTextField();
		sourceTimestepInputField.setColumns(10);
		sourceTimestepInputField.setValue(new Integer(timestep.getSource()));
		sourceTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimestepInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				int sourceValue = ((Number) sourceTimestepInputField
						.getValue()).intValue();
				timestep.setSource(sourceValue);
			}
		});
		sourceTimestepPanel.add(sourceTimestepInputField);
		JLabel sourceUnitLabel = new JLabel(timestepUnit);
		sourceTimestepPanel.add(sourceUnitLabel);

		// target timestep
		JPanel targetTimestepPanel = new JPanel();
		JLabel targetTimestepLabel = new JLabel("Target timestep: ");
		targetTimestepPanel.add(targetTimestepLabel);
		targetTimestepInputField = new JFormattedTextField();
		targetTimestepInputField.setColumns(10);
		targetTimestepInputField.setValue(new Integer(timestep.getTarget()));
		targetTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimestepInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {				
				int targetValue = ((Number) targetTimestepInputField.getValue())
						.intValue();
				timestep.setTarget(targetValue);
			}
		});
		targetTimestepPanel.add(targetTimestepInputField);
		JLabel targetUnitLabel = new JLabel(timestepUnit);
		targetTimestepPanel.add(targetUnitLabel);

		// coupling period
		JPanel couplingPeriodPanel = new JPanel();
		JLabel couplingPeriodLabel = new JLabel("Coupling period: ");
		couplingPeriodPanel.add(couplingPeriodLabel);
		couplingPeriodInputField = new JFormattedTextField();
		couplingPeriodInputField.setColumns(10);
		couplingPeriodInputField.setValue(new Integer(timestep
				.getCouplingPeriod()));
		couplingPeriodInputField.setHorizontalAlignment(JTextField.RIGHT);
		couplingPeriodInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {				
				int couplingPeriodtValue = ((Number) couplingPeriodInputField
						.getValue()).intValue();
				timestep.setCouplingPeriod(couplingPeriodtValue);
			}
		});
		couplingPeriodPanel.add(couplingPeriodInputField);
		JLabel couplingPeriodUnitLabel = new JLabel(timestepUnit);
		couplingPeriodPanel.add(couplingPeriodUnitLabel);

		// operation
		JPanel operationPanel = new JPanel();
		JLabel operationLabel = new JLabel("Operation: ");
		operationPanel.add(operationLabel);
		operationList = new JComboBox<String>(CouplingOperation.toStringArray());
		operationList.setSelectedIndex(0);
		operationList.setBorder(new EmptyBorder(5, 5, 5, 5));
		operationList.addActionListener(new ActionListener() {
			@Override
			public void actionPerformed(ActionEvent event) {
				timestep.setCouplingOperation((String) operationList
						.getSelectedItem());
			}
		});
		operationPanel.add(operationList);

		// source lag
		JPanel sourceTimeLagPanel = new JPanel();
		JLabel sourceTimeLagLabel = new JLabel("Source_TimeLag: ");
		sourceTimeLagPanel.add(sourceTimeLagLabel);
		sourceTimeLagInputField = new JFormattedTextField();
		sourceTimeLagInputField.setColumns(5);
		sourceTimeLagInputField.setValue(new Integer(timestep.getSourceTimeLag()));
		sourceTimeLagInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimeLagInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				int lagValue = ((Number) sourceTimeLagInputField.getValue()).intValue();
				timestep.setSourceTimeLag(lagValue);
			}
		});
		sourceTimeLagPanel.add(sourceTimeLagInputField);
		JLabel lagUnitLabel = new JLabel(timestepUnit);
		sourceTimeLagPanel.add(lagUnitLabel);

		// target lag
		JPanel targetTimeLagPanel = new JPanel();
		JLabel targetTimeLagLabel = new JLabel("Target_TimeLag: ");
		targetTimeLagPanel.add(targetTimeLagLabel);
		targetTimeLagInputField = new JFormattedTextField();
		targetTimeLagInputField.setColumns(5);
		targetTimeLagInputField.setValue(new Integer(timestep.getTargetTimeLag()));
		targetTimeLagInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimeLagInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				int lagValue = ((Number) targetTimeLagInputField.getValue()).intValue();
				timestep.setTargetTimeLag(lagValue);
			}
		});
		targetTimeLagPanel.add(targetTimeLagInputField);
		targetTimeLagPanel.add(lagUnitLabel);

		optionsPanel.add(sourceTimestepPanel);
		optionsPanel.add(targetTimestepPanel);
		optionsPanel.add(couplingPeriodPanel);
		optionsPanel.add(operationPanel);
		optionsPanel.add(sourceTimeLagPanel);
		optionsPanel.add(targetTimeLagPanel);
		return optionsPanel;

	}
	
	private void saveData() {
		// save source timestep
		int sourceValue = ((Number) sourceTimestepInputField.getValue())
				.intValue();
		timestep.setSource(sourceValue);
		// save target timestep
		int targetValue = ((Number) targetTimestepInputField.getValue())
				.intValue();
		timestep.setTarget(targetValue);
		// save coupling period
		int couplingPeriodtValue = ((Number) couplingPeriodInputField
				.getValue()).intValue();
		timestep.setCouplingPeriod(couplingPeriodtValue);
		// save coupling operation
		timestep.setCouplingOperation((String) operationList.getSelectedItem());
		// save lags
		int sourceTimeLagValue = ((Number) sourceTimeLagInputField.getValue()).intValue();
		timestep.setSourceTimeLag(sourceTimeLagValue);
		int targetTimeLagValue = ((Number) targetTimeLagInputField.getValue()).intValue();
		timestep.setTargetTimeLag(targetTimeLagValue);
	}
}
