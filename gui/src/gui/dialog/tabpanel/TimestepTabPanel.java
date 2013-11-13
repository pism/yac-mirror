package gui.dialog.tabpanel;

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

import util.Default;
import xml.CouplingOperation;
import xml.Timestep;
import xml.TimestepUnit;

import model.Connection;

import controller.GuiController;

import gui.dialog.collector.Collector;

public class TimestepTabPanel extends TabPanel {

	private static final long serialVersionUID = 1287116936937629062L;

	private static final String TITLE_TIMESTEP = "Timestep";

	private Timestep timestep = Default.TIMESTEP;
	
	private final String timestepUnit;

	public TimestepTabPanel(Collector collector, Connection connection,
			WindowSizeListener listener, String transientStandardName,
			String grid1, String grid2, TimestepUnit timestepUnit) {
		super(collector, connection, listener, transientStandardName, grid1,
				grid2);
		this.timestepUnit = timestepUnit.toString() + "s";  
		createLayout();
	}

	@Override
	protected void collect() {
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
		final JFormattedTextField sourceTimestepInputField = 
				new JFormattedTextField();
		sourceTimestepInputField.setColumns(10);
		sourceTimestepInputField.setValue(new Integer(timestep.getSource()));
		sourceTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		sourceTimestepInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				int sourceValue = ((Number) sourceTimestepInputField.getValue())
						.intValue();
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
		final JFormattedTextField targetTimestepInputField = 
				new JFormattedTextField();
		targetTimestepInputField.setColumns(10);
		targetTimestepInputField.setValue(new Integer(timestep.getTarget()));
		targetTimestepInputField.setHorizontalAlignment(JTextField.RIGHT);
		targetTimestepInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {				
				int targetValue = ((Number) targetTimestepInputField.getValue())
						.intValue();
				timestep.setSource(targetValue);
			}
		});
		targetTimestepPanel.add(targetTimestepInputField);
		JLabel targetUnitLabel = new JLabel(timestepUnit);
		targetTimestepPanel.add(targetUnitLabel);

		// coupling period
		JPanel couplingPeriodPanel = new JPanel();
		JLabel couplingPeriodLabel = new JLabel("Coupling period: ");
		couplingPeriodPanel.add(couplingPeriodLabel);
		final JFormattedTextField couplingPeriodInputField = 
				new JFormattedTextField();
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
				timestep.setSource(couplingPeriodtValue);
			}
		});
		couplingPeriodPanel.add(couplingPeriodInputField);
		JLabel couplingPeriodUnitLabel = new JLabel(timestepUnit);
		couplingPeriodPanel.add(couplingPeriodUnitLabel);

		// operation
		JPanel operationPanel = new JPanel();
		JLabel operationLabel = new JLabel("Operation: ");
		operationPanel.add(operationLabel);
		final JComboBox<String> operationList = new JComboBox<String>(
				CouplingOperation.toStringArray());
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

		// lag
		JPanel lagPanel = new JPanel();
		JLabel lagLabel = new JLabel("Lag: ");
		lagPanel.add(lagLabel);
		final JFormattedTextField lagInputField = new JFormattedTextField();
		lagInputField.setColumns(10);
		lagInputField.setValue(new Integer(timestep.getLag()));
		lagInputField.setHorizontalAlignment(JTextField.RIGHT);
		lagInputField.addPropertyChangeListener(
				new PropertyChangeListener() {
			@Override
			public void propertyChange(PropertyChangeEvent event) {
				int lagValue = ((Number) lagInputField.getValue()).intValue();
				timestep.setSource(lagValue);
			}
		});
		lagPanel.add(lagInputField);
		JLabel lagUnitLabel = new JLabel(timestepUnit);
		lagPanel.add(lagUnitLabel);

		optionsPanel.add(sourceTimestepPanel);
		optionsPanel.add(targetTimestepPanel);
		optionsPanel.add(couplingPeriodPanel);
		optionsPanel.add(operationPanel);
		optionsPanel.add(lagPanel);
		return optionsPanel;
	}
}
